#include <Lock/TopBar.h>
#include <CZ/AssetBroker/ABCore.h>
#include <CZ/AssetBroker/ABIconKey.h>
#include <CZ/Core/CZBattery.h>
#include <CZ/Core/CZDate.h>
#include <ctime>
#include <string>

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
    for (AKNode *node : std::initializer_list<AKNode*>{ this, &m_clock, &m_battery, &m_batteryText, &m_batteryIcon })
        node->setPassive();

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
    m_clock.setText(CZDate::ClockText());

    // Again at the next minute
    const time_t now { time(nullptr) };
    m_clockTimer.start(UInt32((60 - now % 60) * 1000 + 50));
}

void TopBar::updateBattery() noexcept
{
    const CZBattery battery { CZBattery::Read() };
    m_battery.setVisible(battery.present);

    if (!battery.present)
        return;

    m_batteryText.setText(std::to_string(battery.percent) + " %");

    // Only reloaded when it changes (polled)
    if (std::string name { battery.iconName() }; name != m_batteryIconName)
    {
        m_batteryIconName = std::move(name);
        auto icon { LoadIcon(m_batteryIconName) };
        m_batteryIcon.setImage(icon);
        m_batteryIcon.setVisible(icon != nullptr);
    }
}
