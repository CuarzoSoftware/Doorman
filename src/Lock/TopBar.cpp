#include <Lock/TopBar.h>
#include <Common/Battery.h>
#include <algorithm>
#include <cctype>
#include <clocale>
#include <cstdlib>
#include <ctime>
#include <string>

// Like Firmament's top bar (Firmament::clockText(), keep in sync)
static std::string ClockText() noexcept
{
    const time_t now { time(nullptr) };
    tm local;
    localtime_r(&now, &local);

    // The user's LC_TIME (without changing the process locale)
    static const locale_t loc { newlocale(LC_TIME_MASK, "", (locale_t)0) };
    const auto format = [&local](const char *fmt) {
        char buf[64];
        const size_t n { loc ? strftime_l(buf, sizeof(buf), fmt, &local, loc) : strftime(buf, sizeof(buf), fmt, &local) };
        return std::string(buf, n);
    };

    std::string weekday { format("%a") };
    std::string month { format("%b") };
    const std::string day { format("%-d") };
    const std::string hour { format("%H:%M") };

    // Weekday capitalized ("mar" → "Mar")
    if (!weekday.empty() && (unsigned char)weekday[0] < 0x80)
        weekday[0] = std::toupper((unsigned char)weekday[0]);

    std::string lang;

    for (const char *var : { "LC_ALL", "LC_TIME", "LANG" })
        if (const char *v { getenv(var) }; v && v[0])
        {
            lang = v;
            break;
        }

    // Spanish: day before month and the abbreviation's period ("Mar 10 nov. 11:52")
    if (lang.starts_with("es"))
    {
        if (!month.empty() && month.back() != '.' && month != format("%B"))
            month += '.';

        return weekday + " " + day + " " + month + " " + hour;
    }

    return weekday + " " + month + " " + day + " " + hour;
}

TopBar::TopBar(AKNode *parent) noexcept :
    AKContainer(YGFlexDirectionRow, false, parent),
    m_clockTimer([this](CZTimer*){ updateClock(); }),
    m_batteryTimer([this](CZTimer *timer){
        updateBattery();
        timer->start(LOCK_BATTERY_POLL_MS);
    })
{
    const SkRegion empty;

    for (AKNode *node : std::initializer_list<AKNode*>{ this, &m_clock, &m_battery, &m_batteryText, &m_batteryIcon })
        node->setInputRegion(&empty);

    // Across the top of the screen, the clock centered, the battery at the right
    layout().setPositionType(YGPositionTypeAbsolute);
    layout().setPosition(YGEdgeLeft, 0.f);
    layout().setPosition(YGEdgeTop, 0.f);
    layout().setWidthPercent(100.f);
    layout().setHeight(LOCK_TOPBAR_HEIGHT);
    layout().setJustifyContent(YGJustifyCenter);
    layout().setAlignItems(YGAlignCenter);

    m_clock.setFontSize(LOCK_TOPBAR_FONT_SIZE);
    m_clock.setFontStyle(SkFontStyle(SkFontStyle::kSemiBold_Weight, SkFontStyle::kNormal_Width, SkFontStyle::kUpright_Slant));
    m_clock.setTextColor(CZAdaptiveColor(SK_ColorWHITE));

    m_battery.layout().setPositionType(YGPositionTypeAbsolute);
    m_battery.layout().setPosition(YGEdgeRight, LOCK_TOPBAR_PADDING);
    m_battery.layout().setPosition(YGEdgeTop, 0.f);
    m_battery.layout().setHeight(LOCK_TOPBAR_HEIGHT);
    m_battery.layout().setAlignItems(YGAlignCenter);
    m_battery.layout().setGap(YGGutterColumn, 6.f);
    m_batteryText.setFontSize(LOCK_TOPBAR_FONT_SIZE);
    m_batteryText.setTextColor(CZAdaptiveColor(SK_ColorWHITE));
    m_batteryIcon.setColor(SK_ColorWHITE);

    updateClock();
    updateBattery();
    m_batteryTimer.start(LOCK_BATTERY_POLL_MS);
}

void TopBar::setBarOpacity(SkScalar opacity) noexcept
{
    m_clock.setOpacity(opacity);
    m_batteryText.setOpacity(opacity);
    m_batteryIcon.setOpacity(opacity);
}

void TopBar::updateClock() noexcept
{
    m_clock.setText(ClockText());

    // Again at the next minute
    const time_t now { time(nullptr) };
    m_clockTimer.start(UInt32((60 - now % 60) * 1000 + 50));
}

void TopBar::updateBattery() noexcept
{
    const Battery battery { Battery::Read() };
    m_battery.setVisible(battery.present);

    if (!battery.present)
        return;

    m_batteryText.setText(std::to_string(battery.percent) + " %");

    if (battery.charging)
        m_batteryIcon.setIconFromName("battery_charging_full");
    else if (battery.percent >= 95)
        m_batteryIcon.setIconFromName("battery_full");
    else
        m_batteryIcon.setIconFromName("battery_" + std::to_string(std::clamp(battery.percent * 7 / 100, 0, 6)) + "_bar");
}
