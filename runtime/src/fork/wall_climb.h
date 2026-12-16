// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <cstdint>
#include <cstdlib>

namespace fork::wall_climb {
// The vine probe reads Link's placement BEFORE posMove consumes the animated
// root. Running this collision/animation pair once on the original tick keeps
// the intermediate hand poses out of both the probe and the pull-up handoff.
// Keep the original clock through HANG_CLIMB only if entered from a wall.
struct State {
    uint32_t id = 0, frame = 0;
    bool wall = false;
    bool request(uint32_t player, uint32_t tick, uint32_t action) {
        const bool followsWall = wall && id == player && tick - frame <= 1;
        id = player;
        frame = tick;
        wall = (action >= 0x3D && action <= 0x40) || (action == 0x30 && followsWall);
        return wall;
    }
};

inline bool on() {
    static const char* e = std::getenv("WWHD_FORK_WALL_CLIMB");
    return !e || *e != '0';
}
} // namespace fork::wall_climb
