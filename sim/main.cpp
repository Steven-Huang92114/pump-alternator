// Twelve simulated hours: normal inflow, a storm, then pump 1 fails.
#include <algorithm>
#include <cstdio>
#include "pump_alternator.hpp"
int main() {
    PumpAlternator ctl({});
    float level = 30, peak = 0;
    double hours[2] = {};
    for (uint32_t s = 0; s < 12 * 3600; ++s) {
        const double h = s / 3600.0;
        const float inflow = (h >= 4 && h < 5) ? 6.0f : 1.5f;  // % per minute
        PumpAlternator::Inputs in{level, true, {h >= 8, false}};
        const auto o = ctl.update(in, s * 1000);
        level = std::clamp(level + (inflow - 4.0f * (o.run[0] + o.run[1])) / 60, 0.0f, 100.0f);
        peak = std::max(peak, level);
        for (int p = 0; p < 2; ++p) hours[p] += o.run[p] / 3600.0;
        if (s == 8 * 3600 - 1) std::printf("first 8 h (both healthy): pump 1 %u starts %.2f h, pump 2 %u starts %.2f h\n",
                                           unsigned(ctl.starts(0)), hours[0], unsigned(ctl.starts(1)), hours[1]);
    }
    std::printf("after 12 h (pump 1 failed at 8 h): pump 1 %.2f h, pump 2 %.2f h, peak level %.0f %%\n", hours[0], hours[1], peak);
}
