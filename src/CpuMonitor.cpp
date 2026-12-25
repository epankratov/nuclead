#include "CpuMonitor.hpp"
#include <sys/types.h>
#include <sys/sysctl.h>
#include <algorithm>
#include <cerrno>
#include <stdexcept>
#include <system_error>
#include <string>

namespace nuc {
static size_t readNode(const std::string &name, void *data, size_t size) {
    if (sysctlbyname(name.c_str(), data, &size, nullptr, 0) < 0)
        throw std::system_error(errno, std::generic_category(), name);
    return size;
}

static int readInt(const std::string &name) {
    int value{};
    if (readNode(name, &value, sizeof(value)) != sizeof(value))
        throw std::runtime_error("Unexpected sysctl width: " + name);
    return value;
}

Times CpuMonitor::times() const {
    constexpr auto name = "kern.cp_times";
    auto bytes = readNode(name, nullptr, 0);
    if (!bytes || bytes % (states * sizeof(long)))
        throw std::runtime_error("Unexpected kern.cp_times layout");
    Times result(bytes / sizeof(long));
    if (readNode(name, result.data(), bytes) != bytes)
        throw std::runtime_error("CPU count changed");
    return result;
}

std::vector<double> CpuMonitor::temperatures() const {
    int count = readInt("hw.ncpu");
    if (count < 1)
        throw std::runtime_error("No CPUs");
    std::vector<double> values;
    for (int i = 0; i < count; ++i) {
        auto name = "dev.cpu." + std::to_string(i) + ".temperature";
        int raw = readInt(name);
        if (raw <= 0)
            throw std::runtime_error("Invalid sensor: " + name);
        values.push_back(celsius(raw));
    }
    return values;
}
} // namespace nuc
