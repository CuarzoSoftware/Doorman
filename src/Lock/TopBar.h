#ifndef DOORMAN_TOPBAR_H
#define DOORMAN_TOPBAR_H

#include <Lock/Types.h>
#include <CZ/AK/Nodes/AKContainer.h>
#include <CZ/AK/Nodes/AKText.h>
#include <CZ/AK/Nodes/AKImageFrame.h>
#include <CZ/Core/CZTimer.h>

/**
 * @brief The date and time (centered, like Firmament's top bar clock) and the battery (right) at
 *        the top of the primary screen.
 */
class TopBar final : public AKContainer
{
public:
    TopBar(AKNode *parent = nullptr) noexcept;

    /// Fades it in/out (see Lock::progress()).
    void setBarOpacity(SkScalar opacity) noexcept;

private:
    void updateClock() noexcept;
    void updateBattery() noexcept;
    AKText m_clock { "", this };
    AKContainer m_battery { YGFlexDirectionRow, false, this };
    AKText m_batteryText { "", &m_battery };
    AKImageFrame m_batteryIcon { &m_battery }; // Firmament's battery icons (see updateBattery())
    std::string m_batteryIconName;
    CZTimer m_clockTimer, m_batteryTimer;
};

#endif // DOORMAN_TOPBAR_H
