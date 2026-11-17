#include <Common/Battery.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

static std::string ReadLine(const fs::path &path) noexcept
{
    std::ifstream file { path };
    std::string line;

    if (file)
        std::getline(file, line);

    return line;
}

Battery Battery::Read() noexcept
{
    Battery battery;
    std::error_code ec;
    double now { 0.0 }, full { 0.0 };
    int capacitySum { 0 }, count { 0 };
    bool charging { false }, discharging { false }, notCharging { false }, charged { false };

    for (const auto &entry : fs::directory_iterator("/sys/class/power_supply", ec))
    {
        const fs::path dir { entry.path() };

        // The system's (not a peripheral's: scope Device)
        if (ReadLine(dir / "type") != "Battery" || ReadLine(dir / "scope") == "Device")
            continue;

        const std::string status { ReadLine(dir / "status") };
        battery.present = true;
        charging    |= status == "Charging";
        discharging |= status == "Discharging";
        notCharging |= status == "Not charging";
        charged     |= status == "Full";

        // Weighted by their capacity when known (energy or charge), else averaged
        for (const auto &[n, f] : { std::pair{ "energy_now", "energy_full" }, std::pair{ "charge_now", "charge_full" } })
        {
            const std::string a { ReadLine(dir / n) }, b { ReadLine(dir / f) };

            if (!a.empty() && !b.empty())
            {
                now += std::stod(a);
                full += std::stod(b);
                break;
            }
        }

        if (const std::string capacity { ReadLine(dir / "capacity") }; !capacity.empty())
        {
            capacitySum += std::stoi(capacity);
            count++;
        }
    }

    if (full > 0.0)
        battery.percent = int(now * 100.0 / full + 0.5);
    else if (count > 0)
        battery.percent = capacitySum / count;

    battery.percent = std::clamp(battery.percent, 0, 100);

    // Combined: any charging, else any draining, else on AC (fully charged or not charging)
    if (charging)
        battery.state = Charging;
    else if (discharging)
        battery.state = Discharging;
    else if (notCharging) // Like UPower: fully charged once full (e.g. kept at 100 % on AC)
        battery.state = battery.percent >= 100 ? Full : PluggedIn;
    else if (charged)
        battery.state = Full;

    return battery;
}
