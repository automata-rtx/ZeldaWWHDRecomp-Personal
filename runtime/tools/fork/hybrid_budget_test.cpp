// SPDX-License-Identifier: MPL-2.0
// FORK: standalone synthetic clock. Compile with -Iruntime/src.
#include "fork/hybrid_clock.h"
#include <cassert>
#include <cstdio>

using namespace fork::hybrid;
constexpr int64_t ms = 1000000;

struct Simulation {
    Clock clock;
    Window window;
    int64_t now = 1000 * ms, lastDue = 0, lastTick = 0;
    int pictures = 0, reductions = 0;

    int run(int cap, int64_t cost, int64_t extraStepCost = 0) {
        const int previous = clock.budget;
        const int carry = clock.remainder;
        int steps = 0;
        for (int slot = 0; slot == 0 || slot < window.count; ++slot) {
            clock.finish(now);
            // Mid-window requests must leave this window untouched.
            const auto due = clock.begin(now, slot ? (cap == 60 ? 240 : 60) : cap, slot, window);
            assert(due > lastDue);
            lastDue = due;
            assert(window.rate == clock.budget && window.rate >= 60 && window.rate <= cap);
            assert(window.count == (window.rate + carry) / 30);
            assert(window.first == 30 - carry);
            assert(window.fraction(slot) > 0 && window.fraction(slot) <= 1);
            const bool step = slot == 0 || slot == window.middle;
            steps += step;
            const auto start = clock.dispatch(due, slot, window);
            if (step) {
                if (lastTick && !clock.rebases) assert(start - lastTick == Clock::period/2);
                lastTick = start;
            }
            clock.started = std::max(now, start);
            now = clock.started + cost + (step ? extraStepCost : 0);
            if (clock.release > now) {
                clock.started += clock.release - now;
                now = clock.release;
            }
            ++pictures;
        }
        assert(steps == 2);
        reductions += clock.budget < previous;
        return clock.budget;
    }
};

int main() {
    for (int cap = 60; cap <= 240; ++cap) {
        Simulation s;
        for (int i = 0; i < 30; ++i) {
            s.run(cap, ms);
            assert(s.clock.budget == cap);
        }
        assert(s.pictures == cap && !s.reductions && !s.clock.rebases);
    }
    Simulation live;
    for (int cap : {144, 60, 240, 175, 61, 120, 90, 165}) {
        live.run(cap, ms);
        assert(live.clock.budget == cap && !live.clock.rebases);
    }
    // A 144 cap alternates four and five draws. Five draws exceed one
    // period here, but the shorter windows keep the schedule on time.
    Simulation uneven;
    for (int i = 0; i < 300; ++i) uneven.run(144, 6800000);
    assert(!uneven.reductions && !uneven.clock.rebases);

    Simulation busy;
    for (int i = 0; i < 300; ++i) busy.run(240, 10 * ms);
    std::printf("10 ms/draw: budget %d, reductions %d, rebases %u\n",
                busy.clock.budget, busy.reductions, busy.clock.rebases);
    assert(busy.clock.budget >= 90 && busy.clock.budget <= 100);
    assert(busy.reductions <= 3 && !busy.clock.rebases);
    assert(std::abs(busy.now - 1000 * ms - 300 * Clock::period) < Clock::period);
    busy.run(75, 10 * ms);
    assert(busy.clock.budget == 75);
    busy.run(240, 10 * ms);
    assert(busy.clock.budget <= 100);
    for (int i = 0; i < 120; ++i) busy.run(240, ms);
    assert(busy.clock.budget == 240);

    Simulation mixed;
    for (int i = 0; i < 30; ++i) mixed.run(175, ms);
    for (int i = 0; i < 300; ++i) mixed.run(175, 4 * ms, 9 * ms);
    assert(mixed.clock.budget >= 90 && mixed.clock.budget <= 116);
    assert(!mixed.clock.rebases);

    Simulation stall;
    stall.run(175, ms);
    stall.now = 1000 * ms + 3 * Clock::period;
    stall.run(175, ms);
    assert(stall.clock.rebases == 1 && stall.clock.budget == 60);
    assert(stall.lastTick == 1000 * ms + 3 * Clock::period + Clock::period / 2);
    for (int i = 0; i < 5; ++i) stall.run(175, ms);
    assert(stall.clock.budget == 60);
    for (int i = 0; i < 90; ++i) stall.run(175, ms);
    assert(stall.clock.budget == 175 && stall.clock.rebases == 1);
    std::puts("Hybrid budget: caps, cadence, overload, recovery and stalls OK");
}
