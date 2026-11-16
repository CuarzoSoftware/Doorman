#include <Common/Authenticator.h>
#include <Common/Log.h>
#include <security/pam_appl.h>
#include <sys/eventfd.h>
#include <filesystem>
#include <cstdlib>
#include <cstring>
#include <unistd.h>

using namespace CZ;

static void Wipe(std::string &s) noexcept
{
    if (!s.empty())
        explicit_bzero(s.data(), s.size());

    s.clear();
}

Authenticator::Authenticator(const std::string &user) noexcept : m_user(user)
{
    std::error_code ec;
    m_service = "cz-doorman";

    if (!std::filesystem::exists("/etc/pam.d/cz-doorman", ec) && !std::filesystem::exists("/usr/lib/pam.d/cz-doorman", ec))
    {
        Log(CZWarning, CZLN, "The PAM service cz-doorman isn't installed, using login");
        m_service = "login";
    }

    m_eventFd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);

    if (m_eventFd < 0)
    {
        Log(CZError, CZLN, "eventfd() failed: {}", strerror(errno));
        return;
    }

    // The thread finished: back on the main thread
    m_source = CZEventSource::Make(m_eventFd, EPOLLIN, CZOwn::Borrow, [this](int fd, UInt32, CZEventSource*) {
        eventfd_t value;
        eventfd_read(fd, &value);

        if (m_thread.joinable())
            m_thread.join();

        onResult.notify(m_ok.load());
    });
}

Authenticator::~Authenticator() noexcept
{
    if (m_thread.joinable())
        m_thread.join();

    m_source.reset();

    if (m_eventFd >= 0)
        close(m_eventFd);
}

bool Authenticator::authenticate(std::string &password) noexcept
{
    if (busy() || m_eventFd < 0)
    {
        Wipe(password);
        return false;
    }

    std::string copy { password };
    Wipe(password);
    m_ok = false;
    m_thread = std::thread(&Authenticator::run, this, std::move(copy));
    return true;
}

// Answers PAM's prompts: the password for the hidden ones (the visible ones would be the user name)
static int Conversation(int count, const pam_message **messages, pam_response **responses, void *data) noexcept
{
    const auto *password { static_cast<const std::string*>(data) };
    auto *replies { static_cast<pam_response*>(calloc(size_t(count), sizeof(pam_response))) };

    if (!replies)
        return PAM_BUF_ERR;

    for (int i = 0; i < count; i++)
    {
        switch (messages[i]->msg_style)
        {
        case PAM_PROMPT_ECHO_OFF:
        case PAM_PROMPT_ECHO_ON:
            replies[i].resp = strdup(password->c_str());

            if (!replies[i].resp)
            {
                for (int j = 0; j < i; j++)
                {
                    if (replies[j].resp)
                    {
                        explicit_bzero(replies[j].resp, strlen(replies[j].resp));
                        free(replies[j].resp);
                    }
                }

                free(replies);
                return PAM_BUF_ERR;
            }
            break;
        case PAM_ERROR_MSG:
        case PAM_TEXT_INFO:
        default:
            break;
        }
    }

    *responses = replies;
    return PAM_SUCCESS;
}

void Authenticator::run(std::string password) noexcept
{
    pam_conv conv { &Conversation, &password };
    pam_handle_t *handle { nullptr };
    bool ok { false };

    int ret { pam_start(m_service.c_str(), m_user.c_str(), &conv, &handle) };

    if (ret == PAM_SUCCESS)
    {
        ret = pam_authenticate(handle, 0);
        ok = ret == PAM_SUCCESS;

        if (ok)
            pam_setcred(handle, PAM_REFRESH_CRED); // E.g. Kerberos tickets

        pam_end(handle, ret);
    }
    else
        Log(CZError, CZLN, "pam_start() failed: {}", pam_strerror(handle, ret));

    Wipe(password);
    m_ok = ok;
    eventfd_write(m_eventFd, 1);
}
