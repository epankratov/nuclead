#include "CpuMonitor.hpp"
#include "LedController.hpp"
#include <algorithm>
#include <csignal>
#include <iostream>
#include <memory>
#include <poll.h>
#include <string_view>
#include <syslog.h>
#include <cerrno>
#include <system_error>
static volatile std::sig_atomic_t stopping = 0, reloadRequested = 0;
static void handle(int sig) {
    if (sig == SIGHUP)
        reloadRequested = 1;
    else
        stopping = 1;
}
using Device = std::unique_ptr<nuc::LedController>;
int main(int argc, char **argv) {
    bool dry = false, check = false;
    std::string path = "/usr/local/etc/nuclead.conf";
    for (int i = 1; i < argc; ++i) {
        std::string_view arg = argv[i];
        if (arg == "--version") {
            std::cout << "nuclead 0.2.0\n";
            return 0;
        }
        if (arg == "--config" && i + 1 < argc)
            path = argv[++i];
        else if (arg == "--dry-run")
            dry = true;
        else if (arg == "--check-config")
            check = true;
        else if (arg != "--foreground") {
            std::cerr << "usage: nuclead [--config FILE] [--check-config | "
                         "--dry-run | --foreground | --version]\n";
            return 2;
        }
    }
    openlog("nuclead", LOG_PID | LOG_PERROR, LOG_DAEMON);
    for (int sig : {SIGINT, SIGTERM, SIGHUP})
        std::signal(sig, handle);
    try {
        auto cfg = nuc::readConfig(path);
        if (check) {
            std::cout << path << " OK\n";
            return 0;
        }
        Device ring, button;
        nuc::CpuMonitor cpu;
        nuc::LedPolicy policy;
        nuc::Times prev;
        auto configure = [&](const nuc::Config &c) {
            if (c.restore != cfg.restore && (ring || button))
                throw std::runtime_error(
                    "restart required to change restore_on_exit");
            Device r, b;
            auto initial = c.ring ? cpu.times() : nuc::Times{};
            if (!dry && c.ring && !ring)
                r = std::make_unique<nuc::LedController>("dev.nucled.0.ring",
                                                         c.restore);
            if (!dry && c.button && !button)
                b = std::make_unique<nuc::LedController>("dev.nucled.0.button",
                                                         c.restore);
            if (!c.ring)
                ring.reset();
            if (!c.button)
                button.reset();
            if (r)
                ring = std::move(r);
            if (b)
                button = std::move(b);
            prev.swap(initial);
            cfg = c;
            policy = nuc::LedPolicy(c);
        };
        configure(cfg);
        while (!stopping) {
            if (reloadRequested) {
                reloadRequested = 0;
                try {
                    configure(nuc::readConfig(path));
                    syslog(LOG_NOTICE, "Configuration reloaded");
                } catch (const std::exception &e) {
                    syslog(LOG_ERR, "Keeping previous configuration: %s",
                           e.what());
                }
            }
            if (button)
                button->apply({cfg.brightness, cfg.behavior, cfg.color});
            if (dry && cfg.button)
                std::cout << "button=" << cfg.brightness << "," << cfg.behavior
                          << "," << cfg.color << std::endl;
            if (poll(nullptr, 0, cfg.interval) < 0 && errno != EINTR)
                throw std::system_error(errno, std::generic_category(), "poll");
            if (stopping || reloadRequested || !cfg.ring)
                continue;
            auto next = cpu.times();
            auto busy = nuc::usage(prev, next);
            prev.swap(next);
            if (!busy)
                continue;
            auto temps = cpu.temperatures();
            double peak = *std::max_element(temps.begin(), temps.end());
            auto led = policy.update(peak, *busy);
            if (ring)
                ring->apply(led);
            else {
                std::cout << "CPU " << std::lround(*busy * 100) << "%  C:";
                for (auto t : temps)
                    std::cout << " " << t;
                std::cout << "  max=" << peak << "  ring=" << led.brightness
                          << "," << led.behavior << "," << led.color
                          << std::endl;
            }
        }
        if (ring)
            ring->restore();
        if (button)
            button->restore();
    } catch (const std::exception &e) {
        syslog(LOG_ERR, "%s", e.what());
        return 1;
    }
}
