#include <Lock/Lock.h>
#include <Lock/LockSurface.h>
#include <Common/Images.h>
#include <Common/Log.h>
#include <CZ/Marco/MScreen.h>
#include <CZ/Marco/Extensions/MSessionLockManager.h>
#include <CZ/Core/CZCore.h>
#include <CZ/Core/CZKeymap.h>
#include <CZ/Core/CZEase.h>
#include <linux/input-event-codes.h>
#include <xkbcommon/xkbcommon-keysyms.h>
#include <algorithm>
#include <cstring>

Lock::Lock(std::shared_ptr<MApp> marco) noexcept :
    m_marco(marco),
    m_user(User::Current()),
    m_deskBackground(DeskBackground::Load()),
    m_auth(m_user.name),
    m_anim(0,
        [this](CZAnimation *a){ setProgress(m_from + (m_to - m_from) * m_ease(SkScalar(a->value()))); },
        [this](CZAnimation*){
            setProgress(m_to);

            if (auto done { std::move(m_done) })
                done();
        })
{
    m_auth.onResult.subscribe(this, [this](bool ok){ authenticated(ok); });
}

Lock::~Lock() noexcept
{
    clearPassword();
    m_surfaces.clear();
}

int Lock::run() noexcept
{
    m_manager = m_marco->sessionLockManager();

    if (!m_manager)
    {
        Log(CZFatal, CZLN, "The compositor doesn't support ext-session-lock-v1 (or not for this client)");
        return 1;
    }

    // Once locked the background blurs in. Refused or ended by the compositor: nothing to do
    m_manager->onStateChanged.subscribe(this, [this](MSessionLockManager::State state){
        if (state == MSessionLockManager::Locked)
        {
            Log(CZInfo, CZLN, "Session locked");
            m_media.silence(); // Nothing keeps playing behind the lock
            animateTo(1.f, LOCK_SHOW_MS, [](SkScalar t){ return SkScalar(CZEase::OutCubic(t)); }, nullptr);
        }
    });

    m_manager->onFinished.subscribe(this, [this]{
        if (m_unlocking)
            return;

        Log(CZError, CZLN, "The compositor refused or ended the session lock");
        quit(1);
    });

    m_marco->onScreenPlugged.subscribe(this, [this](MScreen &s){ screenPlugged(s); });
    m_marco->onScreenUnplugged.subscribe(this, [this](MScreen &s){ screenUnplugged(s); });

    for (MScreen *screen : m_marco->screens())
        screenPlugged(*screen);

    // The lock surfaces are created right away (the compositor may wait for them)
    m_manager->lock();

    while (!m_quit && m_marco->running())
        m_marco->dispatch(-1);

    return m_exitCode;
}

std::shared_ptr<RImage> Lock::avatar() noexcept
{
    if (!m_avatarLoaded)
    {
        m_avatarLoaded = true;

        // Sharp up to 2x
        const Int32 px { LOCK_AVATAR_SIZE * 2 };
        m_avatar = Images::Load(m_user.avatarPath(), { px, px }, Images::Fit::Cover);
    }

    return m_avatar;
}

std::shared_ptr<RImage> Lock::backgroundImage(SkISize size) noexcept
{
    if (m_deskBackground.picture.empty())
        return {};

    for (const auto &[s, image] : m_backgrounds)
        if (s == size)
            return image;

    auto image { Images::Load(m_deskBackground.picture, size, m_deskBackground.fit) };
    m_backgrounds.emplace_back(size, image);
    return image;
}

void Lock::screenPlugged(MScreen &screen) noexcept
{
    auto &surface { m_surfaces.emplace_back(std::make_unique<LockSurface>(*this, screen)) };

    // Moved: maybe not the primary one anymore (unsubscribed with the surface)
    screen.onPropsChanged.subscribe(surface.get(), [this](MScreen&, auto){ updatePrimary(); });
    updatePrimary();
}

void Lock::screenUnplugged(MScreen &screen) noexcept
{
    std::erase_if(m_surfaces, [&screen](const auto &s){ return s->screen() == &screen; });
    updatePrimary();
}

void Lock::updatePrimary() noexcept
{
    // The screen at (0, 0) (like Desk), else the first one
    LockSurface *primary { nullptr };

    for (const auto &s : m_surfaces)
    {
        if (!s->screen())
            continue;

        if (s->screen()->props().pos == SkIPoint::Make(0, 0))
        {
            primary = s.get();
            break;
        }

        if (!primary)
            primary = s.get();
    }

    for (const auto &s : m_surfaces)
        s->setPrimary(s.get() == primary);
}

void Lock::setProgress(SkScalar progress) noexcept
{
    m_progress = std::clamp(progress, 0.f, 1.f);

    for (const auto &s : m_surfaces)
        s->applyProgress();
}

void Lock::animateTo(SkScalar target, UInt32 ms, std::function<SkScalar(SkScalar)> ease, std::function<void()> done) noexcept
{
    m_anim.pause();
    m_from = m_progress;
    m_to = target;
    m_ease = std::move(ease);
    m_done = std::move(done);
    m_anim.setDuration(std::max<UInt32>(1, UInt32(ms * std::abs(m_to - m_from))));
    m_anim.reset();
    m_anim.start();
}

void Lock::keyEvent(const CZKeyboardKeyEvent &e) noexcept
{
    if (!e.isPressed || m_unlocking || busy())
        return;

    auto keymap { CZCore::Get()->keymap() };
    const bool ctrl { keymap && (keymap->pressedKeys().contains(KEY_LEFTCTRL) || keymap->pressedKeys().contains(KEY_RIGHTCTRL)) };

    switch (e.symbol)
    {
    case XKB_KEY_Return:
    case XKB_KEY_KP_Enter:
        submit();
        return;
    case XKB_KEY_Escape:
        clearPassword();
        return;
    case XKB_KEY_BackSpace:
        if (ctrl)
        {
            clearPassword();
            return;
        }

        if (!m_password.empty())
        {
            // The last code point
            size_t i { m_password.size() - 1 };

            while (i > 0 && (UInt8(m_password[i]) & 0xC0) == 0x80)
                i--;

            explicit_bzero(m_password.data() + i, m_password.size() - i);
            m_password.resize(i);
            m_passwordLength--;
            onPasswordChanged.notify();
        }
        return;
    default:
        break;
    }

    if (ctrl)
    {
        if (e.symbol == XKB_KEY_u || e.symbol == XKB_KEY_U)
            clearPassword();

        return;
    }

    // Printable text only
    if (e.utf8.empty() || UInt8(e.utf8[0]) < 0x20 || e.utf8[0] == 0x7F)
        return;

    m_password += e.utf8;
    m_passwordLength++;
    onPasswordChanged.notify();
}

void Lock::submit() noexcept
{
    if (m_password.empty() || busy())
        return;

    // The dots stay while it's checked (passwordLength())
    if (!m_auth.authenticate(m_password)) // Wipes it
        return;

    m_checking = true;
    onBusyChanged.notify();
}

void Lock::authenticated(bool ok) noexcept
{
    if (!ok)
    {
        Log(CZInfo, CZLN, "Wrong password");
        m_checking = false;
        m_passwordLength = 0;
        onPasswordChanged.notify();
        onBusyChanged.notify();
        onWrongPassword.notify();
        return;
    }

    // Right: still spinning while it blurs out

    // Blurs out, then unlocks (and exits once the compositor got it)
    Log(CZInfo, CZLN, "Unlocking");
    m_unlocking = true;
    animateTo(0.f, LOCK_HIDE_MS, [](SkScalar t){ return SkScalar(CZEase::InOutCubic(t)); }, [this]{
        m_media.restore(); // Their streams unmuted (paused players stay paused)
        m_manager->unlock();
        wl_display_roundtrip(m_marco->wl.display);
        quit(0);
    });
}

void Lock::clearPassword() noexcept
{
    if (!m_password.empty())
        explicit_bzero(m_password.data(), m_password.size());

    m_password.clear();

    if (m_passwordLength == 0)
        return;

    m_passwordLength = 0;
    onPasswordChanged.notify();
}

void Lock::quit(int code) noexcept
{
    m_media.restore();
    m_exitCode = code;
    m_quit = true;
}
