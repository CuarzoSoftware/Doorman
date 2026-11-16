#ifndef DOORMAN_AUTHENTICATOR_H
#define DOORMAN_AUTHENTICATOR_H

#include <CZ/Core/CZObject.h>
#include <CZ/Core/CZSignal.h>
#include <CZ/Core/CZEventSource.h>
#include <atomic>
#include <memory>
#include <string>
#include <thread>

/**
 * @brief Checks a user's password with PAM, in a thread (PAM blocks, e.g. a delay after a wrong
 *        password): the result is notified on the main thread (onResult).
 *
 * The PAM service is `cz-doorman` (data/pam.d/cz-doorman, installed in sysconfdir/pam.d), or
 * `login` if it's not installed.
 */
class Authenticator final : public CZ::CZObject
{
public:
    Authenticator(const std::string &user) noexcept;
    ~Authenticator() noexcept;

    /// Whether a check is in progress.
    bool busy() const noexcept { return m_thread.joinable(); }

    /**
     * @brief Checks @p password (wiped afterwards, the argument too).
     *
     * @return `false` if busy.
     */
    bool authenticate(std::string &password) noexcept;

    /// The check finished: `true` if the password is right.
    CZ::CZSignal<bool> onResult;

private:
    void run(std::string password) noexcept;
    std::string m_user;
    std::string m_service;
    std::thread m_thread;
    std::atomic<bool> m_ok { false };
    int m_eventFd { -1 };
    std::shared_ptr<CZ::CZEventSource> m_source;
};

#endif // DOORMAN_AUTHENTICATOR_H
