// FORK: detect a held walking pose and correlate live input, physics and drawn motion.
#pragma once
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <utility>
#include "t60/t60_draw_hist.h"

namespace fork::motion {
struct Pose {
    uint32_t action;
    float frame;
};
using Poses = std::deque<std::pair<double, Pose>>;
inline std::atomic<bool> smoothStride{true};
inline std::atomic<bool> smoothFreeCamera{true};
inline bool stable_base(bool stick, bool releasing, bool manualWithoutGesture) {
    return stick || releasing || (manualWithoutGesture && smoothFreeCamera.load());
}
// During continuous locomotion, use one timeline for the joints and actor
// root even when the animation clock advances but the facing or lean steps.
// The previous behaviour (held clocks only) remains available for comparison.
inline bool stride_pose(const Poses& poses, double start, double end, bool smooth) {
    const Pose* first = nullptr;
    const Pose* prev = nullptr;
    bool held = false, interior = false;
    constexpr double eps = t60::draw::hist::kEps;
    for (const auto& sample : poses) {
        if (sample.first < start - eps) continue;
        const Pose& p = sample.second;
        if (!first) {
            if (std::abs(sample.first - start) > eps || (p.action != 6 && p.action != 7 && p.action != 9)) return false;
            first = &p;
        }
        if (p.action != first->action || !std::isfinite(p.frame)) return false;
        if (prev && prev->frame == p.frame) held = true;
        if (std::abs(sample.first - end) < eps)
            return interior && (smooth || held) && first->frame != p.frame;
        if (sample.first > end) break;
        if (prev) interior = true;
        prev = &p;
    }
    return false;
}
inline bool held_pose(const Poses& poses, double start, double end) {
    return stride_pose(poses, start, end, false);
}
inline bool pose_on() {
    static const char* e = std::getenv("WWHD_FORK_LINK_POSE");
    return !e || *e != '0';
}
inline bool stable_camera() {
    static const char* e = std::getenv("WWHD_FORK_CAM_BASE");
    return !e || *e != '0';
}

// Optional separate file. Existing draw/execute trace formats stay unchanged.
inline FILE* log() {
    static FILE* f = []() -> FILE* {
        const char* path = std::getenv("WWHD_FORK_MOTION_LOG");
        if (!path || !*path) return nullptr;
        FILE* out = std::fopen(path, "w");
        if (out) std::fputs("# pass L time N proc lx ly stick target yaw y vy ground hit anim\n"
                            "# pass C world newest manual weight eyeXYZ centerXYZ\n"
                            "# pass R world sample step view bridge held shake appliedWeight\n"
                            "# pass M world frameBlend rootXYZ\n", out);
        return out;
    }();
    return f;
}
}  // namespace fork::motion
