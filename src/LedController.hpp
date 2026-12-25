#pragma once
#include "LedPolicy.hpp"
namespace nuc {
class LedController {
    const char *node;
    bool reset;
    Led original{}, last{};
    bool changed = false;

  public:
    LedController(const char *name, bool restore);
    LedController(const LedController &) = delete;
    LedController &operator=(const LedController &) = delete;
    ~LedController();
    void apply(Led);
    void restore();
};
} // namespace nuc
