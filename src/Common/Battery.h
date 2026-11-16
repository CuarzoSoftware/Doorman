#ifndef DOORMAN_BATTERY_H
#define DOORMAN_BATTERY_H

/// The system battery, from sysfs (/sys/class/power_supply).
struct Battery
{
    /// The laptop's batteries (not devices', e.g. a mouse's), combined. present = false without one.
    static Battery Read() noexcept;

    bool present { false };
    int percent { 0 };
    bool charging { false }; ///< Charging, or full and plugged in
};

#endif // DOORMAN_BATTERY_H
