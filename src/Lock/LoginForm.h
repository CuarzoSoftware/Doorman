#ifndef DOORMAN_LOGINFORM_H
#define DOORMAN_LOGINFORM_H

#include <Lock/PasswordField.h>
#include <CZ/AK/Nodes/AKContainer.h>
#include <CZ/AK/Nodes/AKRoundSolidColor.h>
#include <CZ/AK/Nodes/AKImage.h>
#include <CZ/AK/Nodes/AKFontIcon.h>
#include <CZ/AK/Nodes/AKText.h>
#include <CZ/AK/Effects/AKBackgroundBoxShadowEffect.h>

/**
 * @brief The user's picture in a round frame, their name and the password field (only on the
 *        primary screen, see LockSurface).
 */
class LoginForm final : public AKContainer
{
public:
    LoginForm(Lock &lock, AKNode *parent = nullptr) noexcept;

    /// Fades it in/out (see Lock::progress()).
    void setFormOpacity(SkScalar opacity) noexcept;

    PasswordField field { nullptr };

private:
    Lock &m_lock;
    AKRoundSolidColor m_frame;     // The white ring around the picture
    AKBackgroundBoxShadowEffect m_frameShadow { 18.f, { 0, 2 }, 0x73000000, false, &m_frame };
    AKImage m_avatar { &m_frame };
    AKFontIcon m_avatarIcon;      // Without a picture
    AKText m_name { "", this };
};

#endif // DOORMAN_LOGINFORM_H
