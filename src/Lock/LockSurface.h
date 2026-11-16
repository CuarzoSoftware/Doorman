#ifndef DOORMAN_LOCKSURFACE_H
#define DOORMAN_LOCKSURFACE_H

#include <Lock/LoginForm.h>
#include <Lock/TopBar.h>
#include <CZ/Marco/Roles/MSessionLockSurface.h>
#include <CZ/AK/Nodes/AKBlurImage.h>
#include <CZ/AK/Nodes/AKSolidColor.h>
#include <memory>

/**
 * @brief What a screen shows while locked: the desktop background (Desk's), blurred, and on the
 *        primary screen the login form and the top bar (date and time, battery).
 *
 * Typing on any of them types the password (see Lock::keyEvent()).
 */
class LockSurface final : public MSessionLockSurface
{
public:
    LockSurface(Lock &lock, MScreen &screen) noexcept;

    /// Shows the login form (only the primary screen).
    void setPrimary(bool primary) noexcept;
    bool primary() const noexcept { return m_form != nullptr; }

    /// Applies Lock::progress(): 0 = the sharp background, invisible, 1 = blurred, shown.
    void applyProgress() noexcept;

    AKBlurImage background { nullptr, this };
    AKSolidColor dim { CZAdaptiveColor(SK_ColorBLACK), this };

protected:
    void suggestedSizeChanged() override;
    void keyboardKeyEvent(const CZKeyboardKeyEvent &event) override;

private:
    void applyBackground() noexcept;
    Lock &m_lock;
    std::unique_ptr<LoginForm> m_form;
    std::unique_ptr<TopBar> m_topBar;
    SkISize m_backgroundSize {};
};

#endif // DOORMAN_LOCKSURFACE_H
