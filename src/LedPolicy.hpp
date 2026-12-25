#pragma once
#include "Config.hpp"
#include <stddef.h>
#include <array>
#include <cmath>
#include <optional>
#include <vector>

namespace nuc {
using Times = std::vector<long>;
constexpr size_t states = 5, idle = 4;
constexpr int kelvinOffset = 2731;
inline double celsius(int raw) { return (raw - kelvinOffset) / 10.0; }

// Sum counter deltas across CPUs before dividing. Reject a reset or hotplug.
inline std::optional<double> usage(const Times &before, const Times &after) {
    if (before.size() != after.size() || after.size() % states)
        return {};
    double total = 0, busy = 0;
    for (size_t i = 0; i < after.size(); ++i) {
        if (before[i] < 0 || after[i] < before[i])
            return {};
        auto delta = after[i] - before[i];
        total += delta;
        if (i % states != idle)
            busy += delta;
    }
    if (!total)
        return {};
    return busy / total;
}

struct Led {
    int brightness, behavior, color;
    bool operator==(const Led &) const = default;
};

class LedPolicy {
    Config cfg;
    static constexpr int solid = 4, blink = 1;
    static constexpr std::array colors{4, 1, 6, 3, 2, 5, 5};
    size_t band = 0;
    std::optional<double> load;

  public:
    explicit LedPolicy(Config c = {}) : cfg(c) {}
    Led update(double temp, double busy) {
        while (band + 1 < cfg.thresholds.size() &&
               temp >= cfg.thresholds[band + 1])
            ++band;
        while (band && temp < cfg.thresholds[band] - cfg.hysteresis)
            --band;
        load = load ? *load + cfg.smoothing * (busy - *load) : busy;
        int brightness =
            cfg.minimum + std::lround((cfg.maximum - cfg.minimum) * *load);
        return {temp < cfg.thresholds[0] ? 0 : brightness,
                band + 1 == cfg.thresholds.size() ? blink : solid,
                colors[band]};
    }
};
} // namespace nuc
