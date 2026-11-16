#include <Lock/LockSurface.h>
#include <Lock/Lock.h>
#include <CZ/Marco/MScreen.h>
#include <CZ/Core/Events/CZKeyboardKeyEvent.h>
#include <cmath>

LockSurface::LockSurface(Lock &lock, MScreen &screen) noexcept :
    MSessionLockSurface(&screen),
    m_lock(lock)
{
    // Transparent: fading in shows what's behind (the compositor's blank, or the desktop)
    setColor(SK_ColorTRANSPARENT);
    layout().setFlexDirection(YGFlexDirectionColumn);
    layout().setJustifyContent(YGJustifyCenter);
    layout().setAlignItems(YGAlignCenter);

    const SkRegion empty;

    for (AKNode *node : std::initializer_list<AKNode*>{ &background, &dim })
    {
        node->setInputRegion(&empty);
        node->layout().setPositionType(YGPositionTypeAbsolute);
        node->layout().setPosition(YGEdgeLeft, 0.f);
        node->layout().setPosition(YGEdgeTop, 0.f);
        node->layout().setWidthPercent(100.f);
        node->layout().setHeightPercent(100.f);
    }

    // Typing anywhere types the password
    setKeyboardFocusable(true);
    setKeyboardFocus(true);

    applyProgress();
    setMapped(true);
}

void LockSurface::setPrimary(bool primary) noexcept
{
    if (primary == this->primary())
        return;

    if (primary)
    {
        m_form = std::make_unique<LoginForm>(m_lock, this);
        m_topBar = std::make_unique<TopBar>(this);
    }
    else
    {
        m_form.reset();
        m_topBar.reset();
    }

    applyProgress();
}

void LockSurface::applyProgress() noexcept
{
    const SkScalar t { m_lock.progress() };
    background.setBlurRadius(LOCK_BLUR_RADIUS * t);
    background.setOpacity(t);
    dim.setOpacity(LOCK_DIM_OPACITY * t);

    if (m_form)
        m_form->setFormOpacity(t);

    if (m_topBar)
        m_topBar->setBarOpacity(t);
}

void LockSurface::suggestedSizeChanged()
{
    MSessionLockSurface::suggestedSizeChanged();
    applyBackground();
}

void LockSurface::applyBackground() noexcept
{
    // Decoded for the screen's pixels (the compositor gives the size: its whole screen)
    const Int32 s { std::max(1, screen() ? screen()->props().scale : 1) };
    const SkISize size { suggestedSize().width() * s, suggestedSize().height() * s };

    if (size.isEmpty() || size == m_backgroundSize)
        return;

    m_backgroundSize = size;
    const DeskBackground &bg { m_lock.deskBackground() };
    background.setBackgroundColor(bg.color);
    background.setSizeMode(bg.fit == Images::Fit::Contain ? AKBlurImage::SizeMode::Contain :
                           bg.fit == Images::Fit::Fill ? AKBlurImage::SizeMode::Fill : AKBlurImage::SizeMode::Cover);
    background.setImage(m_lock.backgroundImage(size));
}

void LockSurface::keyboardKeyEvent(const CZKeyboardKeyEvent &event)
{
    MSessionLockSurface::keyboardKeyEvent(event);
    m_lock.keyEvent(event);
    event.accept();
}
