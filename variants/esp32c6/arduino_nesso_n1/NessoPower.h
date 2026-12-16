#pragma once

#include <optional>

struct NessoPowerSample {
    std::optional<bool> externalPower;
    std::optional<bool> charging;
    int batteryVoltageMv = -1;
    int batteryPercent = -1;
};

NessoPowerSample readNessoPower();
