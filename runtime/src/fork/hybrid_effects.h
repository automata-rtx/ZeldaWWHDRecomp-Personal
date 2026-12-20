// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <algorithm>
#include <cstdint>

namespace fork::hybrid {
// The simulation may have advanced to the NEXT midpoint. Display time
// still samples the previous pair. A record-only draw uses the same pair.
struct EffectTime {
    int end;    // index of the displayed interval end, counted back from newest
    float t;    // display fraction of the full interval
    EffectTime(bool afterMidpoint, float phase)
        : end(afterMidpoint ? 1 : 0), t(std::clamp(phase, 0.f, 1.f)) {}
    int newer() const { return end + (t <= .5f); }
    float alpha() const { return 2 * t - (t > .5f); }
    float behind() const { return end + 2 * (1 - t); }

    template<class History>
    static int index(const History& h, uint64_t stamp, int back) {
        constexpr int size = int(sizeof(h.stamp) / sizeof(h.stamp[0]));
        if (back < 0 || back >= h.n || back >= size || uint64_t(back) > stamp) return -1;
        const int j = (h.n - 1 - back) % size;
        return h.stamp[j] == stamp - back ? j : -1;
    }
};
} // namespace fork::hybrid
