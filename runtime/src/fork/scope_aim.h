// SPDX-License-Identifier: MPL-2.0
// FORK: controller gyro only. All angles here are in the game's 65536 units per turn.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace fork::scope {
// Set by the two actual option checks in hdInputManager::orientation.
// The first can short-circuit the second.
inline thread_local bool orientationAllowed = false;

inline bool eligible(uint32_t st0, uint32_t st1, unsigned flags, bool locked) {
    return !locked && (flags & 0x30) == 0x10 && ((st0 & 0x200000) || (st1 & 8)) &&
           !(st0 & (0x40000 | 0x8000000 | 0x100000)) && (!(st1 & 0x100000) || (st1 & 8));
}

// A small change in direction at screen centre moves by angle / tan(fovy/2).
// Replace the game's linear zoom factor, including during a zoom transition.
inline float gain(float speed, float native, float current, float base) {
    if (!(current > 0 && current < 180 && base > 0 && base < 180)) return native;
    constexpr double half = 3.141592653589793 / 360;
    return speed * float(std::min(1., std::tan(current * half) / std::tan(base * half)));
}

struct Input {
    uint64_t last = 0;
    void take(uint64_t serial, float yaw, float pitch, float& x, float& y) {
        // A repeated VPAD read is the same rotation. Do not reapply it.
        x = serial == last ? 0.f : 30.f * yaw;
        y = serial == last ? 0.f : -30.f * pitch;
        last = serial;
    }
};

struct Pose {
    double u, v;
    static int16_t quantize(double value) { return int16_t(int32_t(std::round(value))); }
    void eye(float r, const float* center, float* out) const {
        constexpr double rad = 6.283185307179586 / 65536;
        const double h = r * std::cos(v * rad);
        out[0] = float(center[0] + h * std::sin(u * rad));
        out[1] = float(center[1] + r * std::sin(v * rad));
        out[2] = float(center[2] + h * std::cos(u * rad));
    }
};

struct Turn {
    double fraction = 0;
    int16_t expected = 0;
    uint32_t style = 0;
    bool valid = false;

    // procScope follows the camera's integer heading. Add only what could
    // not fit in that heading. Pitch already has a clamped float accumulator.
    Pose advance(uint32_t id, int16_t base, float yawDegrees, float pitchDegrees) {
        constexpr double units = 65536. / 360;
        const double rest = valid && id == style && expected == base ? fraction : 0.;
        const double u = base + yawDegrees * units + rest;
        style = id;
        valid = true;
        expected = Pose::quantize(u);
        fraction = u - std::round(u);
        return {u, pitchDegrees * units};
    }
};
} // namespace fork::scope
