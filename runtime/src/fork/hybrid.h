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
// A cap-only change invalidates queued work, but the current controller
// read still belongs to the closing step. A restore or mode switch ends it.
inline std::atomic<unsigned> inputSession{0};
// The controller gate runs BEFORE pass_begin. Publish the duration with
// the tick, since the previous pass can still have a different step count.
constexpr uint64_t inputTag = uint64_t(1) << 63;
inline std::atomic<uint64_t> inputTick{0};
inline void beginInput(uint64_t tick, bool half) {
    inputTick.store(tick | (half ? inputTag : 0), std::memory_order_relaxed);
}
struct InputSample {
    uint64_t key;
    bool half;
};
inline InputSample inputSample(uint64_t original) {
    if (current.load(std::memory_order_relaxed) <= 0) return {original, false};
    const auto value = inputTick.load(std::memory_order_relaxed);
    // Keep the Hybrid key space separate from original logic ticks and
    // consecutive across transitions between single steps and pairs.
    return {value | inputTag, (value & inputTag) != 0};
}
inline uint64_t sampleKey(uint64_t original) {
    return inputSample(original).key;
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
    const int old = current.exchange(next, std::memory_order_relaxed);
    if (old == next) return false;
    if (!old || !next) inputSession.fetch_add(1, std::memory_order_relaxed);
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
