// SPDX-License-Identifier: MPL-2.0
// FORK: render thread only. All times are steady-clock nanoseconds.
#pragma once
#include <algorithm>
#include <cstdint>

namespace fork::hybrid {
struct Presentation {
    enum Action { wait, poll, skip };
    static constexpr int64_t tick = 16'683'333; // guest 59.94 Hz, independent of output cap
    static constexpr int64_t blocking = 4'000'000;
    static constexpr unsigned recovery = 16; // enough to see intermittent misses at 50-55 Hz

    // Only eligible swaps call begin. Forget pressure across any interruption,
    // including a protected HUD/capture frame, resize or mode change.
    Action begin(unsigned epoch, uint64_t chain, uint64_t frame, int64_t now) {
        if (epoch != mode || chain != generation || frame != nextFrame ||
            now - previousStart > 250'000'000)
            *this = {};
        mode = epoch;
        generation = chain;
        nextFrame = frame + 1;
        previousStart = now;
        if (!pressure) return wait;
        // Some drivers block inside QueuePresent even with an available image.
        // Spend at most two missed ticks, then always try acquiring again.
        if (debt >= tick) {
            debt -= tick;
            return skip;
        }
        return poll;
    }

    // A failed poll is direct evidence of continued backpressure. Only
    // consecutive available images should restore the blocking path.
    void unavailable() {
        if (pressure) pressure = recovery;
        debt = 0;
    }

    // Only successful QueuePresent calls count. If the rest of the work
    // already exceeds a tick per swap, presentation alone cannot fix it.
    void shown(int64_t now, int64_t acquire, int64_t present) {
        const int64_t elapsed = now - last;
        const int64_t swaps = int64_t(nextFrame - lastShown);
        const bool late = last && elapsed > tick + 500'000 && elapsed < 250'000'000 &&
                          acquire + present >= blocking && elapsed - acquire - present <= swaps * tick;
        last = now;
        lastShown = nextFrame;
        if (!late) {
            consecutive = 0;
            debt = 0;
            if (pressure) --pressure;
            return;
        }
        if (pressure || ++consecutive >= 3) pressure = recovery;
        if (pressure && present >= blocking)
            debt = std::min(2 * tick, debt + std::min(elapsed - tick, present));
        else
            debt = 0;
    }

private:
    unsigned mode = 0, consecutive = 0, pressure = 0;
    uint64_t generation = 0, nextFrame = 0, lastShown = 0;
    int64_t previousStart = 0, last = 0, debt = 0;
};
} // namespace fork::hybrid
