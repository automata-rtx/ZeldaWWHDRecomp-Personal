// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <cstdint>
#include <cstdlib>

namespace fork::wall_climb {
// Legacy probes run before posMove. Keep the original clock through
// HANG_CLIMB only if entered from a wall. Hybrid releases the next pair
// only on fresh evidence from d_a_player_climb_hybrid.h (same latch key).
inline uint32_t key(uint32_t player) { return 0xC11B6000u ^ player; }
inline bool supported(uint32_t action) {
    return (action >= 0x3D && action <= 0x40) || action == 0x30;
}

// The optional wall mod counts seconds and stamina in floats. Round a pair
// of equal half charges once at the endpoint, just like one original add.
// A rate change, gap or external reset starts a new measurement.
struct Amount {
    float start{}, middle{}, delta{};
    uint32_t stamp{};
    bool pending{};
    float add(float value, float full, bool split, uint32_t step) {
        if (split && pending && step - stamp == 1 && value == middle && full == delta) {
            pending = false;
            return start + full;
        }
        pending = split;
        if (!split) return value + full;
        start = value;
        stamp = step;
        delta = full;
        return middle = value + 0.5f * full;
    }
};
struct State {
    uint32_t id = 0, frame = 0;
    bool wall = false;
    bool request(uint32_t player, uint32_t tick, uint32_t action, bool checkedHybrid = false) {
        const bool followsWall = wall && id == player && tick - frame <= 1;
        id = player;
        frame = tick;
        wall = (action >= 0x3D && action <= 0x40) || (action == 0x30 && followsWall);
        return wall && !(checkedHybrid && supported(action));
    }
};

inline bool on() {
    static const char* e = std::getenv("WWHD_FORK_WALL_CLIMB");
    return !e || *e != '0';
}
} // namespace fork::wall_climb
