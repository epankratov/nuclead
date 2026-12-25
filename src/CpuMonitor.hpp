#pragma once
#include "LedPolicy.hpp"
namespace nuc {
class CpuMonitor {
  public:
    Times times() const;
    std::vector<double> temperatures() const;
};
} // namespace nuc
