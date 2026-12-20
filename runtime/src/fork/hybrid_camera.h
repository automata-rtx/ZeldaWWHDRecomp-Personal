// SPDX-License-Identifier: MPL-2.0
// FORK: game-thread observations and draw-only camera math. Degrees right / down.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

namespace fork::hybrid_camera {
struct Pair { float x = 0, y = 0; };
enum class View { none, orbit, aim };
struct Sample {
    View view = View::none;
    Pair stick, delta; // mapped stick at the real step, or integrated degrees
    bool driven() const {
        return stick.x * stick.x + stick.y * stick.y > .01f ||
               std::abs(delta.x) + std::abs(delta.y) > .001f;
    }
};

// Only the camera engine which actually ran may enable a preview. A view
// change, a missing execute or a different camera must not inherit it.
struct Observation {
    unsigned epoch = 0;
    uint64_t tick = 0;
    uint32_t body = 0;
    Sample sample;
    Pair gyroScale; // degrees per radian, with the current style's zoom
    bool mouse = false, precision = false;
    // Exact direction before the game adds a short eye vector to a large sea
    // coordinate. Use only if the final view survived collision unchanged.
    Pair scopeAngle;
    float scopeEye[3]{}, scopeCenter[3]{};
    bool scopeView(const float* eye, const float* center, unsigned message, unsigned hud) const {
        if (!precision || mouse || sample.view != View::aim || hud != 11 || (message && message != 11))
            return false;
        for (int i = 0; i < 3; ++i)
            if (eye[i] != scopeEye[i] || center[i] != scopeCenter[i]) return false;
        return true;
    }
    bool matches(unsigned e, uint64_t t, uint32_t b) const {
        return epoch == e && tick == t && body == b;
    }
};
inline Observation observed;
// The second camera can execute before either draws. Retain the two
// precision observations separately, keyed by the same physical tick.
inline Observation scopes[2];
inline const Observation& forCamera(unsigned epoch, uint64_t tick, uint32_t body) {
    for (const auto& o : scopes)
        if (o.precision && o.matches(epoch,tick,body)) return o;
    return observed;
}
// A mapped, centred stick is a release. No host sample (e.g. a scripted
// route) supplies no evidence of a release or of a pending relative turn.
std::optional<Sample> live(const Observation& real);

constexpr float rad = .01745329252f;
inline float wrap(float degrees) { return std::remainder(degrees, 360.f); }
inline Pair direction(const float* eye, const float* center) {
    float x = eye[0]-center[0], y = eye[1]-center[1], z = eye[2]-center[2];
    return {-std::atan2(x,z)/rad, std::atan2(y,std::hypot(x,z))/rad};
}

// Interpolate the two real samples at the display deadline. Use the last
// measured response for stick curves, inversion, easing and style limits.
// Pending mouse/gyro angles are absolute since the input read, never summed
// across displays. Do not predict through a stop, reversal or blocked axis.
inline float axis(float move, float stick, float now, float pending, float phase) {
    if (phase <= 0) return 0;
    float next = std::abs(stick) > .05f ? move * phase * now / stick : pending;
    float cap = std::min(std::abs(move), 6.f) * phase;
    if (!std::isfinite(next) || next * move <= 0) next = 0;
    return .5f * (std::clamp(next, -cap, cap) - std::copysign(cap, move));
}

struct State {
    unsigned epoch = 0;
    View view = View::none;
    double time = -1, span = 0, previousSpan = 0, firstDraw = 0;
    Pair last, move, previousMove;
    bool ready = false;
    double recoverFrom = -1;
    // Restore the one-step lead over three steps when already turning
    // on the aligned fallback. An ordinary start from rest needs no ramp.
    float leadWeight(double world) const {
        return recoverFrom < 0 ? 1.f : float(std::clamp((world - recoverFrom) / 1.5, 0., 1.));
    }
    // A missed input hook needn't invalidate the actual camera pose.
    // Continue only a known manual orbit with fresh, consecutive poses.
    // Never use a stale input sample, bridge an aim or extrapolate.
    bool bridge(unsigned e, double t, bool stick, bool manualStyle) const {
        return stick && manualStyle && epoch == e && view == View::orbit && t == time + .5;
    }
    void record(unsigned e, View v, double t, Pair angle, double world) {
        if (epoch == e && view == v && time == t) return;
        previousSpan = ready ? span : 0;
        previousMove = move;
        span = t - time;
        firstDraw = world;
        move = {wrap(angle.x - last.x), angle.y - last.y};
        ready = epoch == e && view == v && v != View::none && span > 1e-6 && span <= 1 &&
                std::abs(move.x) < 15 && std::abs(move.y) < 12 && std::abs(angle.y) < 85;
        last = angle;
        epoch = e;
        view = v;
        time = t;
    }
    // A 60 Hz turn leads the world by half a frame. For a whole-frame
    // interval we have only the two frame ends, covering W itself.
    Pair offset(double world, double display, const Sample& real, const std::optional<Sample>& now) const {
        const double target = world + (span == 1 ? 0 : .5);
        const double sinceStart = target - (time - span);
        if (sinceStart < 0) {
            // If the target precedes this segment, use the previous
            // segment's slope. Never project a new reversal backwards.
            const float back = previousSpan > 0 ? float(std::min(1., -sinceStart / previousSpan)) : 0;
            return {-move.x - back * previousMove.x, -move.y - back * previousMove.y};
        }
        // Stop at the newest sample so a release cannot snap back.
        if (target > time) return {};
        const float fraction = float((target - time) / span);
        Pair result{fraction * move.x, fraction * move.y};
        // The first slot of either physical step can fall anywhere on the
        // display grid. Limit the correction by actual age and one display.
        if (now && world > firstDraw && real.driven()) {
            const float window = float(std::min({display, world - firstDraw, sinceStart}) / span);
            if (std::abs(real.stick.x) > .05f || std::abs(real.delta.x) > .001f)
                result.x += axis(move.x, real.stick.x, now->stick.x, now->delta.x, window);
            if (std::abs(real.stick.y) > .05f || std::abs(real.delta.y) > .001f)
                result.y += axis(move.y, real.stick.y, now->stick.y, now->delta.y, window);
        }
        return result;
    }
    // Called on the aligned draw copy. Aim pivots at the eye,
    // free look at the centre. Preserve the aligned radius, bank and FOV.
    bool apply(float* eye, float* center, const Sample& real, const std::optional<Sample>& now,
               double world, double display, float weight, bool preciseScope = false) const {
        if (!ready || !(weight > 0) || !(world >= time - 1.25 && world <= time)) return false;
        const Pair a = direction(eye, center);
        const float yaw = wrap(last.x - a.x), pitch = last.y - a.y;
        if (!(std::abs(yaw) < 45 && std::abs(pitch) < 45)) return false;
        const Pair dAngle = offset(world, display, real, now);
        const float u = (a.x + weight * (yaw + dAngle.x)) * rad;
        const float v = (a.y + weight * (pitch + dAngle.y)) * rad;
        if (!(std::abs(v) < 87*rad)) return false;
        float r = std::hypot(eye[0]-center[0], eye[1]-center[1], eye[2]-center[2]);
        if (!(r > .001f && std::isfinite(r))) return false;
        // Only the temporary look-at ray. At sea a world coordinate's float
        // spacing can exceed the entire turn on a short first-person radius.
        if (preciseScope && view == View::aim) r = std::max(r, 32768.f);
        const float d[] = {-r*std::cos(v)*std::sin(u), r*std::sin(v), r*std::cos(v)*std::cos(u)};
        for (int i=0; i<3; ++i) {
            if (view == View::aim) center[i] = eye[i] - d[i];
            else eye[i] = center[i] + d[i];
        }
        return true;
    }
};
} // namespace fork::hybrid_camera
