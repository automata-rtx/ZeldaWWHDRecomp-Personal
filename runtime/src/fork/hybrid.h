// SPDX-License-Identifier: MPL-2.0
// FORK: fixed two-step gameplay. A rate request never changes a running pair.
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>

namespace fork::hybrid {
inline int forced() {
    static const int rate = [] {
        const char* e = std::getenv("WWHD_FORK_HYBRID_FPS");
        return e && std::atoi(e) > 0 ? std::clamp(std::atoi(e), 60, 240) : 0;
    }();
    return rate;
}
// Positive while enabled, negative remembers the cap while disabled.
inline std::atomic<int> choice{-120};
inline std::atomic<int> current{0};
inline std::atomic<unsigned> generation{0};
// Sample identity supplied by the controller gate before the game step.
// Repeated reads (VPAD/KPAD) and display passes cannot spend input twice.
inline std::atomic<uint64_t> inputTick{0};
inline uint64_t sampleKey(uint64_t original) {
    return current.load(std::memory_order_relaxed) > 0 ? (uint64_t(1) << 63) | inputTick.load(std::memory_order_relaxed) : original;
}
inline bool gamePass = true; // game thread only
inline bool active() { return current.load(std::memory_order_relaxed) > 0; }
inline int output() { return current.load(std::memory_order_relaxed); }
inline int target() { return forced() ? forced() : choice.load(std::memory_order_relaxed); }
inline bool requested() { return target() > 0; }
inline int fps() { return std::abs(target()); }
inline unsigned epoch() { return generation.load(std::memory_order_relaxed); }
inline bool step() { return gamePass; }
inline void request(bool on, int hz = 120) {
    choice.store((on ? 1 : -1) * std::clamp(hz, 60, 240), std::memory_order_relaxed);
}
inline void disable() { request(false, fps()); }
inline bool latch() {
    const int next = std::max(0, target());
    if (current.exchange(next, std::memory_order_relaxed) == next) return false;
    generation.fetch_add(1, std::memory_order_relaxed);
    return true;
}

// Frame fractions use integer display deadlines. Carry unused time to the
// next original frame. At 144 Hz this yields 24 samples over 5 frames, with
// an even gap through the boundaries instead of five uneven subdivisions.
struct Window {
    int rate = 60, first = 30, count = 2, middle = 1;
    void plan(int cap, int& remainder) {
        rate = std::clamp(cap, 60, 240);
        first = 30 - remainder;
        count = (rate + remainder) / 30;
        remainder = (rate + remainder) % 30;
        // First output strictly after each fixed tick. Carry the fractional
        // phase across windows so a midpoint never belongs to an earlier draw.
        middle = (rate + 2 * (30 - first)) / 60;
    }
    int numerator(int slot) const { return first + slot * 30; }
    float fraction(int slot) const { return float(numerator(slot)) / rate; }
    bool partial() const { return numerator(count - 1) < rate; }
};
inline Window window;
inline int midpoint(int passes) {
    return passes == window.count ? window.middle : std::max(1, passes / 2);
}
} // namespace fork::hybrid
