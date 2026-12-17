// FORK (docs/fork/hfr-sky-sea.md#camera-release): the camera's release tail under true logic (decomp build).
//
// Upstream's rot_newest (t60/t60_draw.cpp camera()) draws the camera's orbit direction from its NEWEST step while the
// right stick turns it; everything else of the camera is drawn at the world time W, N - 1 steps behind the newest.
// Upstream ends that on release with weight 0.5, then 0: the direction falls back to W within two steps while W is
// still N - 1 steps behind, so the view swings back by the turn of those steps and forward again (seen at N 4).
//
// Here, after the release the weight stays 1 until W has reached the step of the release (the delayed camera then
// shows where the turn ended, and from there on it replays only the camera's motion after the release), then it ramps
// to 0 by 1 / (2 N) per step. W replays the newest's motion N - 1 steps later, so while the camera slows down the
// ramp's pull back (at most (N - 1) / (2 N) of that motion per step) stays below W's own forward motion: the drawn
// direction keeps moving forward. A press during the tail is a turn again. A cut is handled by the caller (the newest
// whole). Cap: the ramp starts at the latest 3 frames after the release, wherever W is.
//
// Switch: WWHD_FORK_CAM_RELEASE (default 1; 0: upstream's 0.5-then-0 rule).
#pragma once
#include <cmath>
#include <cstdlib>

namespace fork::cam_release {

inline bool on() {
    static const bool v = [] {
        const char* e = std::getenv("WWHD_FORK_CAM_RELEASE");
        return !e || std::atoi(e) != 0;
    }();
    return v;
}

struct State {
    bool tail = false;     // released, the weight not yet 0
    double release = 0.0;  // the newest step's time (30 Hz frames) on the last turned step
    float w = 0.0f;        // the weight of the newest direction
};

// Hybrid draws between real camera samples. Fade the lead on that same
// timeline so the handoff cannot skip alternate displays on release.
inline float display(State& s, bool manual, double tn, double world) {
    if (manual) {
        s = {false, tn, 1.f};
    } else if (s.w > 0.f) {
        // The centre follows whole-frame endpoints. A midpoint stop
        // reaches that curve only at the following endpoint.
        const double elapsed = world - std::ceil(s.release);
        if (elapsed >= 2 || tn - s.release > 3 || tn < s.release) s = {};
        else {
            s.tail = true;
            if (elapsed > 0) s.w = float(1. - .5 * elapsed);
        }
    }
    return s.w;
}

// Once per new newest step. manual: the stick turns the camera on that step; tn: that step's time; world: the time the
// camera is drawn at on this pass (W); n: steps per 30 Hz frame. Returns the weight of the newest direction.
inline float step(State& s, bool manual, double tn, double world, int n) {
    constexpr double kEps = 1e-6;
    constexpr double kCapFrames = 3.0;
    if (manual) {
        s.tail = false;
        s.release = tn;
        s.w = 1.0f;
        return s.w;
    }
    if (s.w <= 0.0f) {
        s.tail = false;
        return 0.0f;
    }
    s.tail = true;
    const bool caught_up = world >= s.release - kEps || tn - s.release > kCapFrames;
    if (caught_up) {
        s.w -= 1.0f / (2.0f * (float)(n > 1 ? n : 1));
        if (s.w <= 0.0f) s.w = 0.0f, s.tail = false;
    }
    return s.w;
}

}  // namespace fork::cam_release
