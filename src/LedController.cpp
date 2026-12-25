#include "LedController.hpp"
#include <sys/types.h>
#include <sys/sysctl.h>
#include <syslog.h>
#include <cerrno>
#include <cstdio>
#include <system_error>
namespace nuc {
LedController::LedController(const char *name, bool restore)
    : node(name), reset(restore) {
    char buf[128]{};
    size_t size = sizeof(buf) - 1;
    if (sysctlbyname(node, buf, &size, nullptr, 0) < 0)
        throw std::system_error(errno, std::generic_category(), node);
    auto &x = original;
    if (std::sscanf(buf, "status=0x00 brightness=%d behavior=%d color=%d",
                    &x.brightness, &x.behavior, &x.color) != 3 ||
        x.brightness < 0 || x.brightness > 100 || x.behavior < 0 ||
        (reset && x.behavior == 0) || x.behavior > 7 || x.color < 0 ||
        x.color > 7)
        throw std::runtime_error(
            std::string("Cannot restore initial node state: ") + buf);
    last = original;
}
static void writeLed(const char *node, Led x) {
    char buf[16];
    int n = std::snprintf(buf, sizeof(buf), "%d,%d,%d", x.brightness,
                          x.behavior, x.color);
    if (n < 0 || static_cast<size_t>(n) >= sizeof(buf))
        throw std::runtime_error("Invalid node command");
    if (sysctlbyname(node, nullptr, nullptr, buf, n) < 0)
        throw std::system_error(errno, std::generic_category(), node);
}
void LedController::apply(Led x) {
    if (x == last)
        return;
    changed = true;
    writeLed(node, x);
    last = x;
}
void LedController::restore() {
    if (changed && reset)
        writeLed(node, original);
    changed = false;
}
LedController::~LedController() {
    try {
        restore();
    } catch (const std::exception &e) {
        syslog(LOG_ERR, "Restore failed: %s", e.what());
    }
}
} // namespace nuc
