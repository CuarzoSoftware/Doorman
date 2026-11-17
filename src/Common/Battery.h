#ifndef DOORMAN_BATTERY_H
#define DOORMAN_BATTERY_H

/// The system battery, from sysfs (/sys/class/power_supply).
struct Battery
{
    /// The laptop's batteries (not devices', e.g. a mouse's), combined. present = false without one.
    static Battery Read() noexcept;

    /// Like UPower's (see Firmament's Status::applyBattery()).
    enum State
    {
        Discharging,
        Charging,
        Full,     ///< On AC, fully charged
        PluggedIn ///< On AC, not charging (e.g. a charge threshold)
    };

    bool present { false };
    int percent { 0 };
    State state { Discharging };
};

#endif // DOORMAN_BATTERY_H
