// FORK (docs/fork/hfr-play-issues.md): the true-logic camera drawn on a smooth curve between its kept steps.
//
// Upstream's camera draw (t60/t60_draw.cpp camera()) blends the two kept steps around the world time W in a straight
// line. While nobody turns the camera, the kept steps are the 30 Hz frame ends (part 2), so the drawn camera moves at
// a constant speed inside each frame and changes speed only at frame ends: an easing camera (the follow camera's turn
// behind a sideways run, a settle) shows 30 Hz speed steps at 90 / 120 fps (a play log: 11 % of the passes at the frame
// start moved more than 40 % off the frame's mean; 0.1 - 1.8 % at the other steps).
//
// Steady horizontal turns use a circular arc (path_offset). Other movement
// takes a cubic Hermite curve through the same two steps. The tangent at the earlier step is
// the segment before it (scaled to time), the tangent at the later step is this segment's own slope: the tangent at a
// step is the same when the segment ending there and the one starting there are drawn, so the speed is continuous at
// the steps, and no future step is needed (no added delay). The curve passes through every kept step (the frame ends
// stay exact). Per axis a tangent against the segment's direction, or beyond 3 times its slope, is clamped (the
// Fritsch-Carlson monotone rule): a stop or a reversal does not overshoot. Only the eye and centre; the field of view,
// up and bank stay linear. Not across a cut (the caller's cam_snap of either segment), nor when the step before is
// missing or far apart in time. Draw only: the game's logic does not see it.
//
// Switch: WWHD_FORK_CAM_SMOOTH (default 1; 0: upstream's straight line).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace fork::cam_smooth {

inline bool on() {
    static const bool v = [] {
        const char* e = std::getenv("WWHD_FORK_CAM_SMOOTH");
        return !e || std::atoi(e) != 0;
    }();
    return v;
}

// One axis: p0 at t0 (the kept step before), pa at ta, pb at tb; f in (0, 1) the fraction from pa to pb. Returns the
// curve's offset from the straight line at f (added to the linear blend, so the caller's other blending stays).
inline float axis_offset(float p0, float pa, float pb, double t0, double ta, double tb, float f) {
    const double d = pb - pa;                           // this segment (per segment time)
    double ma = (pa - p0) * (tb - ta) / (ta - t0);      // the segment before, scaled to this segment's time
    double mb = d;
    if (d == 0.0 || (ma > 0.0) != (d > 0.0)) ma = 0.0;  // (a stop or a reversal: no overshoot)
    else if (std::abs(ma) > 3.0 * std::abs(d)) ma = 3.0 * d;
    const double t = f, t2 = t * t, t3 = t2 * t;
    const double h = (2 * t3 - 3 * t2 + 1) * pa + (t3 - 2 * t2 + t) * ma + (-2 * t3 + 3 * t2) * pb + (t3 - t2) * mb;
    return (float)(h - (pa + t * d));
}

// With equal-length steps around a bend, independent X/Z clamps flatten
// the turning points. Use the signed turn of the two horizontal chords to
// trace the intervening arc at constant angular speed. Ease back to the
// axis curves for changes of speed or sharp corners. No lookahead.
inline void path_offset(const float* p0, const float* a, const float* b,
                        double t0, double ta, double tb, float f, float* out) {
    for (int i = 0; i < 3; ++i) out[i] = axis_offset(p0[i], a[i], b[i], t0, ta, tb, f);
    if (std::abs((tb - ta) - (ta - t0)) > 1e-6 || !(f > 0 && f < 1)) return;
    const double ux = a[0] - p0[0], uz = a[2] - p0[2];
    const double vx = b[0] - a[0], vz = b[2] - a[2];
    const double u2 = ux*ux + uz*uz, v2 = vx*vx + vz*vz;
    const double dot = ux*vx + uz*vz, cross = ux*vz - uz*vx;
    if (!(u2 > 1e-4 && v2 > 1e-4 && dot > 0 && std::abs(cross) > 1e-5 * dot)) return;
    const double ratio = std::sqrt(std::min(u2,v2) / std::max(u2,v2));
    const double half = 0.5 * std::atan2(cross, dot);
    const double weight = std::clamp((ratio - 0.75) / 0.20, 0., 1.) *
                          std::clamp(2.0 * std::abs(half) / (1.0 - ratio + 1e-6), 0., 1.) *
                          std::clamp((0.48 - std::abs(half)) / 0.20, 0., 1.);
    if (weight <= 0) return;
    const double length = std::sin(f * half) / std::sin(half);
    const double along = length * std::cos((f - 1) * half) - f;
    const double across = length * std::sin((f - 1) * half);
    out[0] += float(weight * (along * vx - across * vz - out[0]));
    out[2] += float(weight * (along * vz + across * vx - out[2]));
}

// The curve for the camera blended at f between step a and step b (`out` holds the caller's blend: the eye on its arc
// around the centre). The centre moves by the curve's offset; the eye keeps its blended distance from the centre and
// turns by the curve's offset of the eye-centre vector (the arc's own bend is the blend's: only the vector's
// direction takes the curve, so the arc is not bent twice).
inline void apply(const float* eye0, const float* eyea, const float* eyeb, const float* c0, const float* ca, const float* cb,
                  double t0, double ta, double tb, float f, float* eye, float* center) {
    constexpr double kEps = 1e-6;
    // (the step before must lie at most two frames before this segment: an older one is no tangent of this motion)
    if (!(f > 0.0f && f < 1.0f) || !(ta - t0 > kEps) || !(tb - ta > kEps) || ta - t0 > 2.0 + kEps) return;
    float v[3], len2 = 0.0f, vlen2 = 0.0f;
    float shift[3];
    path_offset(c0, ca, cb, t0, ta, tb, f, shift);
    for (int i = 0; i < 3; i++) {
        const float rel = eye[i] - center[i];
        v[i] = rel + axis_offset(eye0[i] - c0[i], eyea[i] - ca[i], eyeb[i] - cb[i], t0, ta, tb, f);
        len2 += rel * rel;
        vlen2 += v[i] * v[i];
        center[i] += shift[i];
    }
    const float k = vlen2 > 1e-12f ? std::sqrt(len2 / vlen2) : 1.0f;
    for (int i = 0; i < 3; i++) eye[i] = center[i] + v[i] * k;
}

// blend_shaken projected up onto the earlier view. Projecting that result again
// after changing yaw would tilt the horizon. Start with the original reference
// vectors instead. Keep authored tilt and let the game apply bank separately.
inline void finish_up(const float* a, const float* b, float f, const float* eye, const float* center, float* up) {
    float dir[3], ref[3], len2 = 0.0f, dot = 0.0f;
    for (int i = 0; i < 3; ++i) {
        dir[i] = center[i] - eye[i];
        ref[i] = a[i] + (b[i] - a[i]) * f;
        len2 += dir[i] * dir[i];
        dot += ref[i] * dir[i];
    }
    if (!(len2 > 1e-6f)) return;
    float norm2 = 0.0f;
    for (int i = 0; i < 3; ++i) {
        ref[i] -= dir[i] * (dot / len2);
        norm2 += ref[i] * ref[i];
    }
    // Looking straight up/down or opposite reference vectors: retain the
    // blend's existing fallback instead of normalising a vanishing vector.
    if (!(norm2 > 1e-8f)) return;
    const float inv = 1.0f / std::sqrt(norm2);
    for (int i = 0; i < 3; ++i) up[i] = ref[i] * inv;
}

}  // namespace fork::cam_smooth
