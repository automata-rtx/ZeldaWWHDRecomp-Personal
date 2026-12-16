// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <atomic>
#include <cstdint>

namespace fork_bloom {
enum Stage : uint8_t { Unknown = 0, Extract = 1, Horizontal = 2, Vertical = 4 };
constexpr unsigned kComplete = Extract | Horizontal | Vertical;
constexpr unsigned kUnsupported = 8;
constexpr float kScale = 3.0f;

// Discover the actual draw variants on the original grid, never via
// speculative shader prebuild. Only switch at a frame boundary, once the
// extract and BOTH filters have a supported layout.
struct State {
    std::atomic<bool> requested{true};
    std::atomic<unsigned> seen{0};
    std::atomic<bool> active{false};

    void observe(Stage stage) {
        const unsigned bit = stage == Unknown ? kUnsupported : unsigned(stage);
        if (!(seen.load() & bit)) seen.fetch_or(bit);
    }
    bool latch() {
        const bool next = requested.load() && seen.load() == kComplete;
        return active.exchange(next) != next;
    }
    float scale() const { return active.load() ? kScale : 1.f; }
    bool dense(Stage stage, uint32_t unit, bool claimed, float targetScale) const {
        return stage != Unknown && !unit && claimed && targetScale == kScale && active.load();
    }
};
inline State state;
} // namespace fork_bloom
