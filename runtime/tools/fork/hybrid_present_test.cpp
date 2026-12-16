// SPDX-License-Identifier: MPL-2.0
// FORK: standalone synthetic clock, no Vulkan or guest.
#include "fork/hybrid_present.h"
#include <cassert>
#include <cstdio>

using Policy = fork::hybrid::Presentation;
constexpr int64_t ms = 1'000'000;
struct Stream {
    Policy policy;
    int64_t now = ms;
    uint64_t frame = 0, chain = 1;
    unsigned epoch = 1;
    Policy::Action begin() { return policy.begin(epoch, chain, frame++, now); }
    void show(int64_t interval, int64_t acquire, int64_t present) {
        now += interval;
        policy.shown(now, acquire, present);
    }
    void slow(bool queue) {
        for (int i = 0; i < 4; ++i) {
            assert(begin() == Policy::wait);
            show(2 * Policy::tick, queue ? 0 : 28 * ms, queue ? 28 * ms : 0);
        }
    }
};

int main() {
    // Busy but on time, slow work outside WSI, and isolated stutters.
    Stream normal;
    for (int i = 0; i < 600; ++i) {
        assert(normal.begin() == Policy::wait);
        if (i % 23 == 0) normal.show(45 * ms, 0, 40 * ms);
        else if (i < 200) normal.show(Policy::tick, 4 * ms, 11 * ms);
        else if (i < 400) normal.show(8 * ms, 6 * ms, 0);
        else normal.show(32 * ms, 0, 6 * ms);
    }

    // Acquisition stalls, then a persistently slow compositor, then recovery.
    Stream fifo;
    fifo.slow(false);
    for (int i = 0; i < 240; ++i) {
        assert(fifo.begin() == Policy::poll);
        if (i % 6 == 0) {
            fifo.policy.unavailable();
            fifo.now += Policy::tick;
        } else fifo.show(Policy::tick, 0, 0);
    }
    for (int i = 0; i < 32; ++i) {
        assert(fifo.begin() != Policy::skip);
        fifo.show(Policy::tick, 0, 0);
    }
    assert(fifo.begin() == Policy::wait);

    // QueuePresent itself blocks at 30 Hz. Still attempt every other image.
    Stream queue;
    queue.slow(true);
    for (int i = 0; i < 120; ++i) {
        assert(queue.begin() == Policy::skip);
        queue.now += ms;
        assert(queue.begin() == Policy::poll);
        queue.show(2 * Policy::tick - ms, 0, 28 * ms);
    }
    assert(queue.begin() == Policy::skip);
    assert(queue.begin() == Policy::poll);
    queue.show(120 * ms, 0, 110 * ms);
    assert(queue.begin() == Policy::skip);
    assert(queue.begin() == Policy::skip);
    assert(queue.begin() == Policy::poll);

    // A 50 Hz QueuePresent should cost roughly one swap in six, not half.
    Stream fifty;
    int skipped = 0;
    for (int i = 0; i < 600; ++i) {
        if (fifty.begin() == Policy::skip) ++skipped;
        else fifty.show(20 * ms, 0, 14 * ms);
    }
    assert(skipped >= 98 && skipped <= 100);

    // Do not carry missed deadlines across changes or protected swaps.
    for (int change = 0; change < 4; ++change) {
        Stream reset;
        reset.slow(true);
        if (change == 0) ++reset.epoch;
        if (change == 1) ++reset.chain;
        if (change == 2) ++reset.frame;
        if (change == 3) reset.now += 300 * ms;
        assert(reset.begin() == Policy::wait);
    }
    std::puts("Hybrid presentation policy passed");
}
