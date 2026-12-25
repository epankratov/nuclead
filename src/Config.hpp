#pragma once
#include <array>
#include <string>
namespace nuc {
struct Config {
    int interval = 1000, minimum = 15, maximum = 100, hysteresis = 2;
    double smoothing = 0.35;
    bool restore = true, ring = true, button = false;
    int brightness = 100, behavior = 4, color = 1;
    std::array<int, 7> thresholds{0, 40, 50, 60, 70, 80, 90};
};
Config readConfig(const std::string &path);
} // namespace nuc
