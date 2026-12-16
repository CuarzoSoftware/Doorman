#ifndef DOORMAN_LOCK_H
#define DOORMAN_LOCK_H

#include <Lock/Types.h>
#include <Common/User.h>
#include <CZ/AK/AKDesktopBackground.h>
#include <Common/Authenticator.h>
#include <Common/Media.h>
#include <CZ/Marco/MApp.h>
#include <CZ/Core/CZObject.h>
#include <CZ/Core/CZSignal.h>
#include <CZ/Core/CZLinearAnimation.h>
#include <CZ/Core/Events/CZKeyboardKeyEvent.h>
#include <functional>
#include <memory>
#include <string>
#include <vector>

/**
 * @brief The lock screen (cz-doorman-lock): locks the session until the user's password is typed.
 *
 * Locks it through ext-session-lock-v1 (see MSessionLockManager), with a LockSurface on each
 * screen. Once locked, the desktop background blurs in (and the login form fades in); once the
 * password is right, it blurs out and the session is unlocked.
 */
class Lock final : public CZObject
{
public:
    /// @p marco: created before (the members need its CZCore).
    Lock(std::shared_ptr<MApp> marco) noexcept;
    ~Lock() noexcept;

    /// Runs until unlocked (0), or the session can't be locked (1).
    int run() noexcept;

    const User &user() const noexcept { return m_user; }
    std::shared_ptr<RImage> avatar() noexcept;
    const AKDesktopBackground &deskBackground() const noexcept { return m_deskBackground; }

    /// The desktop background picture for a screen of @p size pixels (nullptr: just the color).
    std::shared_ptr<RImage> backgroundImage(SkISize size) noexcept;

    /// 0: hidden (the sharp background, transparent), 1: shown (blurred, opaque). Eased.
    SkScalar progress() const noexcept { return m_progress; }

    size_t passwordLength() const noexcept { return m_passwordLength; }

    /// Checking the password (and once right, until unlocked): the field shows a spinner.
    bool busy() const noexcept { return m_checking; }

    /// A key typed on any of the screens: the password.
    void keyEvent(const CZKeyboardKeyEvent &event) noexcept;

    CZSignal<> onPasswordChanged;
    CZSignal<> onBusyChanged;
    CZSignal<> onWrongPassword;

private:
    void screenPlugged(MScreen &screen) noexcept;
    void screenUnplugged(MScreen &screen) noexcept;
    void updatePrimary() noexcept;
    void setProgress(SkScalar progress) noexcept;
    void animateTo(SkScalar target, UInt32 ms, std::function<SkScalar(SkScalar)> ease, std::function<void()> done) noexcept;
    void submit() noexcept;
    void authenticated(bool ok) noexcept;
    void clearPassword() noexcept;
    void quit(int code) noexcept;

    std::shared_ptr<MApp> m_marco; // First: destroyed last
    User m_user;
    AKDesktopBackground m_deskBackground;
    std::shared_ptr<RImage> m_avatar;
    bool m_avatarLoaded { false };
    std::vector<std::pair<SkISize, std::shared_ptr<RImage>>> m_backgrounds;

    MSessionLockManager *m_manager { nullptr };
    std::vector<std::unique_ptr<LockSurface>> m_surfaces;

    Authenticator m_auth;
    Media m_media; // Silences the session while locked
    std::string m_password;
    size_t m_passwordLength { 0 }; // Characters (code points)
    bool m_unlocking { false };
    bool m_checking { false };

    SkScalar m_progress { 0.f };
    SkScalar m_from { 0.f }, m_to { 0.f };
    std::function<SkScalar(SkScalar)> m_ease;
    std::function<void()> m_done;
    CZLinearAnimation m_anim;

    bool m_quit { false };
    int m_exitCode { 0 };
};

#endif // DOORMAN_LOCK_H
