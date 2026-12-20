// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <cstdint>
#include "hybrid.h"
#include "../input_map.h"

namespace fork::hybrid {
// One state transition per button per gameplay read. Alternating edges
// of a single bit are losslessly represented by a count until saturation.
// Other buttons never have to wait behind this one. Protected by input::g_mu.
struct Buttons {
    unsigned generation = 0;
    uint64_t last = 0, delivered = 0;
    uint8_t queued[64]{};
    uint64_t seen = 0;
    struct Snapshot {
        uint64_t tick = ~uint64_t(0), bits = 0;
        unsigned session = 0;
    } read;

    // Queue the two resolved views together. menu_on/off are relative to
    // the *same* play bits and cannot be copied from a later physical poll.
    // Capture cancels pending taps. input_map::generation() also changes
    // when prompts switch during a read, so it cannot identify capture.
    void sample(uint64_t now, const input::PadState& pad, bool listening) {
        const uint64_t bits = pad.buttons | (uint64_t(input_map::menu_buttons(pad)) << 32);
        const auto e = epoch();
        if (!listening || e != generation || !seen || now - seen > 100) {
            // SDL can poll again between the cap latch and an actor read.
            // Rebase the queue without rewriting an already delivered tap.
            const auto previous = read;
            const bool continuous = listening && seen && now - seen <= 100;
            *this = {};
            if (continuous) read = previous;
            generation = e;
            delivered = last = bits;
            seen = listening ? now : 0;
            return;
        }
        for (unsigned i = 0; i < 64; ++i) {
            if ((bits ^ last) & (uint64_t(1) << i)) {
                // Bound the queue during stalls. Collapse the oldest pair
                // together, preserving the final physical state.
                if (queued[i] == 4) queued[i] -= 2;
                ++queued[i];
            }
        }
        seen = now;
        last = bits;
    }

    void take(uint64_t now, input::PadState& pad) {
        if (!seen || now - seen > 100) {
            *this = {};
            return;
        }
        // steps_run advances between the controller poll and an actor's
        // input::read(). Only the next controller poll owns the next edge.
        const uint64_t tick = sampleKey(0);
        const unsigned session = inputSession.load(std::memory_order_relaxed);
        if (read.tick != tick || read.session != session) {
            if (generation != epoch()) {
                *this = {};
                return;
            }
            for (unsigned i = 0; i < 64; ++i)
                if (queued[i]) {
                    --queued[i];
                    delivered ^= uint64_t(1) << i;
                }
            read = {tick, delivered, session};
        }
        pad.buttons = uint32_t(read.bits);
        input_map::set_menu_buttons(pad, uint32_t(read.bits >> 32));
    }
};
} // namespace fork::hybrid
