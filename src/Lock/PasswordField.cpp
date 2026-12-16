#include <Lock/PasswordField.h>
#include <CZ/Core/CZEase.h>
#include <cmath>

PasswordField::PasswordField(AKNode *parent) noexcept :
    AKRoundSolidColor(LOCK_FIELD_COLOR, CZBorderRadius::Make(LOCK_FIELD_HEIGHT / 2), parent),
    m_blink([this](CZTimer *timer){
        m_caretOn = !m_caretOn;
        updateOpacity();
        timer->start(LOCK_CARET_BLINK_MS);
    }),
    m_shake(LOCK_SHAKE_MS,
        [this](CZAnimation *a){
            // A damped oscillation (three back and forths)
            const SkScalar t { SkScalar(a->value()) };
            layout().setPosition(YGEdgeLeft, std::sin(t * SkScalar(M_PI) * 6.f) * (1.f - t) * LOCK_SHAKE_AMPLITUDE);
        },
        [this](CZAnimation*){ layout().setPosition(YGEdgeLeft, 0.f); })
{
    setPassive();
    layout().setWidth(LOCK_FIELD_WIDTH);
    layout().setHeight(LOCK_FIELD_HEIGHT);
    layout().setPositionType(YGPositionTypeRelative);
    layout().setJustifyContent(YGJustifyCenter);
    layout().setAlignItems(YGAlignCenter);
    layout().setPadding(YGEdgeHorizontal, LOCK_FIELD_HEIGHT / 2);
    enableChildrenClipping(true);

    m_row.setPassive();
    m_row.layout().setAlignItems(YGAlignCenter);
    m_row.layout().setMaxWidth(LOCK_FIELD_WIDTH - LOCK_FIELD_HEIGHT);

    for (AKText *text : { &m_placeholder, &m_dots })
    {
        text->setPassive();
        text->setFontSize(LOCK_FIELD_FONT_SIZE);
    }

    m_placeholder.setTextColor(CZAdaptiveColor(LOCK_PLACEHOLDER));
    m_dots.setTextColor(CZAdaptiveColor(SK_ColorWHITE));
    m_dots.setFontSize(LOCK_FIELD_FONT_SIZE + 2.f);
    m_dots.setVisible(false);

    m_caret.setPassive();
    m_caret.layout().setWidth(2);
    m_caret.layout().setHeight(18);
    m_caret.insertBefore(&m_placeholder); // Empty: before the placeholder

    // At the right, vertically centered. Only while busy (see setBusy())
    m_spinner.setSpokeColor(SK_ColorWHITE);
    m_spinner.setVisible(false);
    m_spinner.stop();
    m_spinner.layout().setPositionType(YGPositionTypeAbsolute);
    m_spinner.layout().setPosition(YGEdgeRight, (LOCK_FIELD_HEIGHT - LOCK_SPINNER_SIZE) / 2.f);
    m_spinner.layout().setPosition(YGEdgeTop, (LOCK_FIELD_HEIGHT - LOCK_SPINNER_SIZE) / 2.f);

    m_blink.start(LOCK_CARET_BLINK_MS);
    updateOpacity();
}

void PasswordField::setLength(size_t length) noexcept
{
    if (length == m_length)
        return;

    m_length = length;

    // Long passwords: the last dots (the row is clipped on the left)
    std::string dots;
    dots.reserve(std::min<size_t>(length, 32) * 3);

    for (size_t i = 0; i < std::min<size_t>(length, 32); i++)
        dots += "•";

    m_dots.setText(dots);
    m_dots.setVisible(length > 0);
    m_placeholder.setVisible(length == 0);

    // The caret: after the dots, or before the placeholder
    if (length > 0)
    {
        m_caret.insertAfter(&m_dots);
        m_caret.layout().setMargin(YGEdgeLeft, 2);
        m_caret.layout().setMargin(YGEdgeRight, 0);
    }
    else
    {
        m_caret.insertBefore(&m_placeholder);
        m_caret.layout().setMargin(YGEdgeLeft, 0);
        m_caret.layout().setMargin(YGEdgeRight, 3);
    }

    // Typing shows the caret right away
    m_caretOn = true;
    m_blink.start(LOCK_CARET_BLINK_MS);
    updateOpacity();
}

void PasswordField::setBusy(bool busy) noexcept
{
    if (busy == m_busy)
        return;

    m_busy = busy;
    m_spinner.setVisible(busy);

    if (busy)
        m_spinner.start();
    else
        m_spinner.stop();
    updateOpacity();
}

void PasswordField::shake() noexcept
{
    m_shake.start();
}

void PasswordField::setFieldOpacity(SkScalar opacity) noexcept
{
    m_opacity = opacity;
    updateOpacity();
}

void PasswordField::updateOpacity() noexcept
{
    const SkScalar o { m_opacity * (m_busy ? 0.6f : 1.f) };
    setOpacity(m_opacity);
    m_placeholder.setOpacity(o);
    m_dots.setOpacity(o);
    m_caret.setOpacity(m_busy || !m_caretOn ? 0.f : m_opacity);
    m_spinner.setOpacity(m_opacity);
}
