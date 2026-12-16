// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <cstdint>

namespace fork::hybrid {
// One state transition per button per gameplay read. Alternating edges
// of a single bit are losslessly represented by a count until saturation.
// Other buttons never have to wait behind this one. Protected by input::g_mu.
struct Buttons {
    unsigned generation = 0;
    uint32_t last = 0, delivered = 0;
    uint8_t queued[32]{};
    uint64_t seen = 0;
    uint64_t lastRead = ~uint64_t(0);

    void sample(unsigned epoch, uint64_t now, uint32_t bits, bool listening) {
        if (!listening || epoch != generation || !seen || now - seen > 100) {
            *this = {};
            generation = epoch;
            delivered = last = bits;
            seen = listening ? now : 0;
            return;
        }
        for (unsigned i = 0; i < 32; ++i) {
            if ((bits ^ last) & (uint32_t(1) << i)) {
                // Bound the queue during stalls. Collapse the oldest pair
                // together, preserving the final physical state.
                if (queued[i] == 4) queued[i] -= 2;
                ++queued[i];
            }
        }
        seen = now;
        last = bits;
    }

    uint32_t take(unsigned epoch, uint64_t now, uint32_t raw, uint64_t tick) {
        if (generation != epoch || !seen || now - seen > 100) {
            *this = {};
            return raw;
        }
        // VPAD and KPAD can both read the same mapped controller.
        if (lastRead == tick) return delivered;
        lastRead = tick;
        for (unsigned i = 0; i < 32; ++i)
            if (queued[i]) {
                --queued[i];
                delivered ^= uint32_t(1) << i;
            }
        return delivered;
    }
};
} // namespace fork::hybrid
