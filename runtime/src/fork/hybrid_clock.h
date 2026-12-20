// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "hybrid.h"
#include "../t60/t60.h"
#include <numeric>

namespace fork::hybrid {
// The port uses a 59.94 Hz guest clock. Only the display budget adapts to load.
// A stall may rebase the deadline, never charge the stall to a jump or a timer.
struct Clock {
    static constexpr int64_t period = 2 * 16683333LL;
    int64_t origin = 0, started = 0, work = 0;
    int remainder = 0, budget = 0;
    unsigned rebases = 0;
    bool initialized = false;
    // FORK: filter work and sample counts together. A fractional rate can
    // alternate short and long windows even under a perfectly steady load.
    int64_t meanWork = 0, meanScaledCount = 0;
    int lastCap = 0, headroom = 0;
    int64_t begin(int64_t now, int cap, int slot, Window& w) {
        if (!slot) {
            cap = std::clamp(cap, 60, 240);
            if (!initialized) {
                initialized = true;
                origin = now;
                budget = cap;
            } else {
                origin += period;
                // Estimate pressure against the *next picture* on the old
                // grid. Fractional caps can still be on time when the prior
                // render overlaps the next nominal input deadline.
                const int next = 2*(30 - remainder);
                const int shift = 1 + (next - 1) % std::gcd(60, w.rate);
                const auto late = now - (origin + period * (next-shift) / (2*w.rate));
                // Scale the draw count by the guest second before averaging
                // so the filter retains fractional samples in integer math.
                const int64_t count = w.count * 30 * period;
                meanWork = meanScaledCount ? (3 * meanWork + work) / 4 : work;
                meanScaledCount = meanScaledCount ? (3 * meanScaledCount + count) / 4 : count;
                const auto capacity = [](int64_t cost, int64_t scaledCount, int percent) {
                    const int64_t hz = scaledCount * percent / 100 / std::max<int64_t>(1, cost);
                    return int(std::clamp<int64_t>(hz, 60, 240));
                };
                const int safe = capacity(meanWork, meanScaledCount, 95);
                if (now - origin >= period * 2) {
                    // A one-off stall says little about the next scene.
                    budget = 60;
                    origin = now;
                    meanScaledCount = 0;
                    headroom = 0;
                    ++rebases;
                } else if (work > period && late > period / 8 && (safe < budget || late > period / 2)) {
                    // React quickly to a load spike. Reserve extra time to
                    // catch up when already half a frame behind.
                    const int limit = capacity(work, count, late > period / 2 ? 80 : 95);
                    budget = std::min({budget, safe, limit});
                    headroom = 0;
                } else if (cap != lastCap) {
                    // Apply lower caps immediately. A higher cap may use
                    // measured spare capacity without restarting the clock.
                    if (budget == lastCap && late <= 0) budget = std::max(budget, safe);
                    headroom = 0;
                } else if (budget < cap && late <= period / 16 && safe > budget) {
                    if (++headroom >= 6) {
                        budget = std::min(safe, budget + budget / 10);
                        headroom = 0;
                    }
                } else {
                    headroom = 0;
                }
            }
            lastCap = cap;
            budget = std::min(cap, budget);
            work = 0;
            w.plan(budget, remainder);
        }
        return origin + period * w.numerator(slot) / w.rate;
    }
    // Fixed physical deadlines, including during budget changes. Translate
    // the *picture* grid by its minimum positive phase so the earliest
    // presentation coincides with its update. Never shift the input clock.
    int64_t nextInput(bool hold) const { return origin + (hold ? period / 2 : period); }
    // ControllerManager runs before pass_begin. Predict the same step as
    // dispatch, including unpaced reads and a single-step scene fallback.
    template<class Wait>
    bool inputStep(bool interpolating, bool hold, int phase, int passes, bool inFrame, Wait wait) const {
        const bool multi = interpolating && t60::selected_n() > 1;
        const bool read = multi ? t60::next_pass_step(true, hold, hold ? phase + 1 : 0, passes)
                                : !interpolating || !hold;
        if (read && active() && !inFrame) {
            if (multi && initialized) wait(nextInput(hold));
            const bool half = multi && (hold || !t60::next_pass_first(true, false, 0, passes));
            beginInput(t60::steps_run() + 1, half);
        }
        return read;
    }
    int64_t release = 0;
    int64_t dispatch(int64_t due, int slot, const Window& w) {
        const int quantum = std::gcd(60, w.rate);
        const int phase = 1 + (2 * w.first - 1) % quantum;
        const bool physical = slot == 0 || slot == w.middle;
        const auto picture = due - period * phase / (2 * w.rate);
        const auto start = physical ? origin + (slot ? period / 2 : 0) : picture;
        release = start < picture ? picture : 0;
        return start;
    }
    void finish(int64_t now) {
        if (started) work += std::clamp<int64_t>(now - started, 0, period * 4);
        started = 0;
    }
};
} // namespace fork::hybrid
