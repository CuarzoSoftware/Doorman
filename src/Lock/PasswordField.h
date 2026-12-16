#ifndef DOORMAN_PASSWORDFIELD_H
#define DOORMAN_PASSWORDFIELD_H

#include <Lock/Types.h>
#include <CZ/AK/Nodes/AKActivityIndicator.h>
#include <CZ/AK/Nodes/AKRoundSolidColor.h>
#include <CZ/AK/Nodes/AKContainer.h>
#include <CZ/AK/Nodes/AKSolidColor.h>
#include <CZ/AK/Nodes/AKText.h>
#include <CZ/Core/CZLinearAnimation.h>
#include <CZ/Core/CZTimer.h>

/**
 * @brief Shows the password being typed (dots, never the text) with a blinking caret after them,
 *        or before the placeholder while empty. The text itself is kept by Lock: this only shows
 *        its length. While it's checked a spinner spins at its right.
 */
class PasswordField final : public AKRoundSolidColor
{
public:
    PasswordField(AKNode *parent = nullptr) noexcept;

    void setLength(size_t length) noexcept;

    /// Checking it: dimmed dots, no caret, the spinner spinning.
    void setBusy(bool busy) noexcept;

    /// Shakes sideways (wrong password).
    void shake() noexcept;

    /// Fades the whole field (see LoginForm::setFormOpacity()).
    void setFieldOpacity(SkScalar opacity) noexcept;

private:
    void updateOpacity() noexcept;
    AKContainer m_row { YGFlexDirectionRow, false, this };
    AKText m_placeholder { "Enter Password", &m_row };
    AKText m_dots { "", &m_row };
    AKSolidColor m_caret { CZAdaptiveColor(SK_ColorWHITE), &m_row };
    AKActivityIndicator m_spinner { LOCK_SPINNER_SIZE, this };
    CZTimer m_blink;
    CZLinearAnimation m_shake;
    size_t m_length { 0 };
    bool m_busy { false };
    bool m_caretOn { true };
    SkScalar m_opacity { 1.f };
};

#endif // DOORMAN_PASSWORDFIELD_H
