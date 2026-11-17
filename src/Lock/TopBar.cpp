#include <Lock/TopBar.h>
#include <Common/Battery.h>
#include <CZ/AssetBroker/ABCore.h>
#include <CZ/AssetBroker/ABIconKey.h>
#include <cmath>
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

// Firmament's battery icons (Status::applyBattery()), from the same themes (DEFAULT_ICON_THEME,
// FALLBACK_ICON_THEME in its Types.h): keep in sync
static std::string BatteryIconName(const Battery &battery) noexcept
{
    // battery-level-{0..100}[-charging|-charged|-plugged-in]-symbolic
    const int level { std::clamp(int(std::lround(battery.percent / 10.0)) * 10, 0, 100) };
    std::string suffix;

    if (battery.state == Battery::Charging)                      suffix = "-charging";
    else if (battery.state == Battery::Full && level == 100)     suffix = "-charged";
    else if (battery.state == Battery::Full ||
             battery.state == Battery::PluggedIn)                 suffix = "-plugged-in";

    return "battery-level-" + std::to_string(level) + suffix + "-symbolic";
}

static std::shared_ptr<RImage> LoadIcon(const std::string &name) noexcept
{
    auto ab { ABCore::GetOrMake() };

    if (!ab)
        return {};

    // Rasterized for up to 3x screens (shrunk to fit, see SizeMode::Contain)
    ABIconKey key;
    key.names = { name };
    key.size = LOCK_TOPBAR_ICON_SIZE * 3;
    key.themes = { "WhiteSur-light", "WhiteSur", "" };
    return ab->icon(key, { key.size, key.size });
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
    // Symbolic: tinted like the text
    m_batteryIcon.layout().setWidth(LOCK_TOPBAR_ICON_SIZE);
    m_batteryIcon.layout().setHeight(LOCK_TOPBAR_ICON_SIZE);
    m_batteryIcon.setSizeMode(AKImageFrame::SizeMode::Contain);
    m_batteryIcon.setAlignment(CZAlignCenter);
    m_batteryIcon.enableReplaceImageColor(true);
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

    // Only reloaded when it changes (polled)
    if (std::string name { BatteryIconName(battery) }; name != m_batteryIconName)
    {
        m_batteryIconName = std::move(name);
        auto icon { LoadIcon(m_batteryIconName) };
        m_batteryIcon.setImage(icon);
        m_batteryIcon.setVisible(icon != nullptr);
    }
}
