#include <Lock/Spinner.h>
#include <CZ/AK/Events/AKBakeEvent.h>
#include <CZ/Ream/RPass.h>
#include <CZ/skia/core/SkCanvas.h>
#include <cmath>

// A full turn per second
static constexpr UInt32 StepMs { 1000 / 12 };

Spinner::Spinner(Int32 size, AKNode *parent) noexcept :
    AKBakeable(parent),
    m_timer([this](CZTimer *timer){
        m_step = (m_step + 1) % Spokes;
        addChange(CHStep);
        addDamage(AK_IRECT_INF);

        if (m_spinning)
            timer->start(StepMs);
    })
{
    const SkRegion empty;
    setInputRegion(&empty);
    layout().setWidth(size);
    layout().setHeight(size);
    setVisible(false);
}

void Spinner::setSpinning(bool spinning) noexcept
{
    if (spinning == m_spinning)
        return;

    m_spinning = spinning;
    setVisible(spinning);

    if (spinning)
    {
        m_step = 0;
        addChange(CHStep);
        addDamage(AK_IRECT_INF);
        m_timer.start(StepMs);
    }
    else
        m_timer.stop();
}

void Spinner::bakeEvent(const AKBakeEvent &e)
{
    if (e.damage.isEmpty() && !e.changes.testAnyOf(CHStep, CHSize))
        return;

    auto pass { e.surface->beginPass(RPassCap_SkCanvas) };

    if (!pass)
        return;

    const SkIRect bounds { SkIRect::MakeSize(worldRect().size()) };
    SkCanvas &c { *pass->getCanvas() };
    c.save();
    c.clipIRect(bounds);
    c.clear(SK_ColorTRANSPARENT);

    const SkScalar r { std::min(bounds.width(), bounds.height()) / 2.f };
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeCap(SkPaint::kRound_Cap);
    paint.setStrokeWidth(r * 0.2f);
    c.translate(bounds.width() / 2.f, bounds.height() / 2.f);

    for (int i = 0; i < Spokes; i++)
    {
        // The leading spoke (m_step) is opaque, the ones behind it fade out
        const int behind { (m_step - i + Spokes) % Spokes };
        paint.setColor(SkColorSetA(SK_ColorWHITE, U8CPU(255 * (1.f - 0.8f * behind / float(Spokes - 1)))));

        const SkScalar a { SkScalar(i) * 2.f * SkScalar(M_PI) / Spokes - SkScalar(M_PI_2) };
        const SkScalar cs { std::cos(a) }, sn { std::sin(a) };
        c.drawLine(cs * r * 0.5f, sn * r * 0.5f, cs * r * 0.88f, sn * r * 0.88f, paint);
    }

    c.restore();
    e.damage.op(bounds, SkRegion::kUnion_Op);
}
