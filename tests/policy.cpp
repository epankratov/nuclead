#include "LedPolicy.hpp"
using namespace nuc;
int main() {
    Times a(10), b{10, 10, 10, 10, 60, 0, 0, 0, 0, 100};
    if (usage(a, b) != 0.2 || usage(a, a) || usage(b, a) || usage(a, {1}))
        return 1;
    if (celsius(3201) != 47)
        return 2;
    LedPolicy p;
    if (p.update(47, 0) != Led{15, 4, 1})
        return 3;
    if (p.update(50, 1) != Led{45, 4, 6})
        return 4;
    if (p.update(48, 1).color != 6 || p.update(47, 1).color != 1)
        return 5;
    if (LedPolicy{}.update(90, 1) != Led{100, 1, 5})
        return 6;
    if (p.update(95, 0).behavior != 1 || p.update(30, 0).color != 4)
        return 7;
}
