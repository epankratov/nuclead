#include "Config.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <set>
#include <stdexcept>
namespace nuc {
static std::string trim(std::string s) {
    auto start = s.find_first_not_of(" \t\r");
    if (start == s.npos)
        return {};
    return s.substr(start, s.find_last_not_of(" \t\r") - start + 1);
}
Config readConfig(const std::string &path) {
    std::ifstream in(path);
    if (!in)
        throw std::runtime_error("Cannot open " + path);
    Config c;
    std::set<std::string> seen;
    std::string section, line;
    int number = 0;
    const std::array<std::string, 7> bands{"blue", "cyan", "green",   "yellow",
                                           "pink", "red",  "critical"};
    try {
        while (std::getline(in, line)) {
            ++number;
            line = trim(line.substr(0, line.find_first_of("#;")));
            if (line.empty())
                continue;
            if (line.front() == '[' && line.back() == ']') {
                section = trim(line.substr(1, line.size() - 2));
                if (section != "general" && section != "temperature" &&
                    section != "ring" && section != "button")
                    throw std::runtime_error("unknown section");
                continue;
            }
            auto pos = line.find('=');
            if (pos == line.npos)
                throw std::runtime_error("expected key = value");
            auto name = trim(line.substr(0, pos)), key = section + "." + name,
                 v = trim(line.substr(pos + 1));
            if (!seen.insert(key).second)
                throw std::runtime_error("duplicate " + key);
            auto integer = [&](int low, int high) {
                size_t used;
                int x = std::stoi(v, &used);
                if (used != v.size() || x < low || x > high)
                    throw std::runtime_error("invalid " + key);
                return x;
            };
            auto boolean = [&] {
                if (v != "yes" && v != "no")
                    throw std::runtime_error("expected yes or no");
                return v == "yes";
            };
            if (key == "general.interval")
                c.interval = integer(100, 60000);
            else if (key == "general.hysteresis")
                c.hysteresis = integer(0, 30);
            else if (key == "general.restore_on_exit")
                c.restore = boolean();
            else if (key == "general.smoothing") {
                size_t used;
                c.smoothing = std::stod(v, &used);
                if (used != v.size() || !(c.smoothing > 0 && c.smoothing <= 1))
                    throw std::runtime_error("expected 0 < smoothing <= 1");
            } else if (key == "ring.enabled")
                c.ring = boolean();
            else if (key == "button.enabled")
                c.button = boolean();
            else if (key == "ring.brightness_min")
                c.minimum = integer(0, 100);
            else if (key == "ring.brightness_max")
                c.maximum = integer(0, 100);
            else if (key == "button.brightness")
                c.brightness = integer(0, 100);
            else if (key == "button.color") {
                if (v == "blue")
                    c.color = 1;
                else if (v == "amber")
                    c.color = 2;
                else if (v == "off")
                    c.color = 0;
                else
                    c.color = integer(0, 3);
            } else if (key == "button.behavior")
                c.behavior = v == "solid" ? 4 : integer(1, 7);
            else if (section == "temperature") {
                auto it = std::find(bands.begin(), bands.end(), name);
                if (it == bands.end())
                    throw std::runtime_error("unknown threshold");
                c.thresholds[it - bands.begin()] = integer(0, 150);
            } else if (!((key == "ring.mode" && v == "cpu") ||
                         (key == "button.mode" && v == "static")))
                throw std::runtime_error("unknown setting or mode: " + key);
        }
        if (in.bad() || seen.empty())
            throw std::runtime_error("empty or unreadable configuration");
        if (c.minimum > c.maximum)
            throw std::runtime_error("brightness_min exceeds brightness_max");
        for (size_t i = 1; i < c.thresholds.size(); ++i)
            if (c.thresholds[i] <= c.thresholds[i - 1])
                throw std::runtime_error("thresholds must increase");
    } catch (const std::exception &e) {
        throw std::runtime_error(path + ":" + std::to_string(number) + ": " +
                                 e.what());
    }
    return c;
}
} // namespace nuc
