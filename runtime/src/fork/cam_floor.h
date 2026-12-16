// FORK (docs/fork/hfr-play-issues.md): the turned camera while Link stands on a 30 Hz floor.
//
// On a floor whose actor is unconverted (the ship, a floating platform, a raft: buoyant floors among them) the decomp
// holds Link at 30 Hz (d_a_player_main_04.cpp t60_hold30_request: he runs on the tick30 step only and is drawn
// interpolated, so he is smooth). The camera draw (t60_draw.cpp camera()) has two forms: while nobody turns the camera it
// is drawn between its exact frame ends (smooth), while the player turns it the per-step pictures are kept (part 3).
// Those pictures chase a Link who stands still on the frame's earlier steps and jumps with the floor on its tick30 step,
// so the turned camera moved with the floor in 30 Hz stairs (seen in play: camera turns stutter on the ship and on
// buoyant floors, the follow camera is smooth there).
//
// Here, while Link is held and the camera is turned, the drawn camera is moved (eye and centre together, a pure
// translation) so its centre is the centre between the exact frame ends at W: the floor's motion comes from the frame
// ends, the turn (the eye about the centre) from the pictures as before. Ramped in and out over a few passes (no step
// when the hold or the turn starts). Draw only.
//
// Switch: WWHD_FORK_CAM_FLOOR (default 1; 0: off).
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <utility>

#include "interp_camera.h"
#include "t60/t60_draw_hist.h"

namespace fork::cam_floor {

inline bool on() {
    static const bool v = [] {
        const char* e = std::getenv("WWHD_FORK_CAM_FLOOR");
        return !e || std::atoi(e) != 0;
    }();
    return v;
}

struct State {
    std::deque<std::pair<double, interp::camera::CamState>> ends;  // the camera's frame ends (tick30 steps)
    float w = 0.0f;                                                  // the weight of the move (ramped)
    uint64_t pass = ~0ull;                                           // the pass the weight last moved on
};

// a frame end of the camera (its step at a whole frame)
inline void frame_end(State& s, double time, const interp::camera::CamState& cam) {
    t60::draw::hist::stamp(s.ends, time, cam);
}

// once per camera draw: want = Link held at 30 Hz and the camera turned (the picture form); w: the world time drawn;
// out: the drawn camera, moved in place
inline void apply(State& s, bool want, double w, uint64_t pass, interp::camera::CamState& out) {
    constexpr float kRamp = 0.125f;  // per pass (8 passes: 2 frames at 120 fps)
    if (pass != s.pass) {
        s.pass = pass;
        s.w = want ? std::min(1.0f, s.w + kRamp) : std::max(0.0f, s.w - kRamp);
    }
    if (s.w <= 0.0f || s.ends.size() < 2) return;
    const auto p = t60::draw::hist::pick(s.ends, w);
    if (p.a < 0 || p.a == p.b) return;  // (not between two frame ends: as drawn)
    const auto& a = s.ends[p.a].second;
    const auto& b = s.ends[p.b].second;
    float none = 1e30f;
    if (interp::camera::cam_snap(a, b, none)) return;  // (a cut: as drawn)
    for (int i = 0; i < 3; i++) {
        const float c = a.center[i] + p.f * (b.center[i] - a.center[i]);
        const float d = s.w * (c - out.center[i]);
        out.center[i] += d;
        out.eye[i] += d;
    }
}

}  // namespace fork::cam_floor
