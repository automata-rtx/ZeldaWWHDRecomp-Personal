// FORK (docs/fork/hfr-play-issues.md): Link's place drawn on the camera's curve between his frame ends.
//
// The camera (follow / lock-on / ride ... in the whole form) is drawn between its exact frame ends (t60_draw.cpp
// camera(), part 2; fork/cam_smooth.h puts that on a smooth curve). Link is drawn at his own steps. His speed is decided
// once a 30 Hz frame, and moves that the original decides inside a frame start on the frame's tick30 step (the side hop,
// the back jump, landings: d_a_player_main_03.cpp reads the do-status there), so his steps inside a frame are not on the
// line between his frame ends: in a play log the camera's speed changed 3 passes before Link's at every hop, and Link
// slid against the camera by the difference (seen in play: the camera snaps when a side hop lands; Link jerky moving
// left and right).
//
// Here every model of Link's is moved (a translation of all its joints, his pose as drawn) so his place (the actor's
// current.pos, kept per step) follows the camera centre's interpolation rule
// through his frame ends (fork/cam_smooth.h path_offset).
// Frame ends stay exact; nothing is added in time. Not when a frame end is missing (the history keeps 3 frames at N 4),
// across a jump of more than kCut between two frame ends or between the curve and the step root (a warp, a void-out),
// nor while a whole-form carrier carries him (the carry correction spreads that motion already). Draw only.
//
// Switch: WWHD_FORK_LINK_ROOT (default 1; 0: drawn at his steps as upstream).
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <deque>
#include <utility>
#include <vector>

#include "fork/cam_smooth.h"
#include "interp_joints.h"
#include "t60/t60_draw_hist.h"

namespace fork::link_root {

inline bool on() {
    static const bool v = [] {
        const char* e = std::getenv("WWHD_FORK_LINK_ROOT");
        return !e || std::atoi(e) != 0;
    }();
    return v;
}

constexpr float kCut = 150.0f;  // units: a larger frame-end jump or offset is no motion to smooth

// Link's place (fopAc_ac_c::current.pos, +0x314) per step, stamped with the step time when his models are drawn (read
// once per pass before any of his models is moved, so every model of the pass takes the same move)
using Steps = std::deque<std::pair<double, std::array<float, 3>>>;
constexpr uint32_t kActorPos = 0x314;

struct State {
    uint32_t proc = 0, id = 0;
    Steps steps;
};

inline void record(State& s, uint32_t proc, uint32_t id, double time, const float pos[3]) {
    if (s.proc != proc || s.id != id) s = State{}, s.proc = proc, s.id = id;
    t60::draw::hist::stamp(s.steps, time, std::array<float, 3>{pos[0], pos[1], pos[2]});
}

// The move (d) at world time w: the curve's place minus the place as drawn from the steps (linear between the two kept
// steps around w). False: no move.
inline bool offset(const State& s, double w, bool frameBlend, float d[3], bool physical = false) {
    constexpr double kEps = t60::draw::hist::kEps;
    const Steps& st = s.steps;
    if (st.size() < 2) return false;
    const double F1 = std::floor(w + kEps), frac = w - F1;
    if (!(frac > kEps && frac < 1.0 - kEps)) return false;  // (at a frame end: drawn exactly)
    const std::array<float, 3>*e0 = nullptr, *e1 = nullptr, *e2 = nullptr;
    for (const auto& x : st) {
        if (std::fabs(x.first - (F1 - 1.0)) < kEps) e0 = &x.second;
        if (std::fabs(x.first - F1) < kEps) e1 = &x.second;
        if (std::fabs(x.first - (F1 + 1.0)) < kEps) e2 = &x.second;
    }
    if (!e1 || !e2) return false;
    const auto p = t60::draw::hist::pick(st, w);
    const auto& sa = st[p.a].second;
    const auto& sb = st[p.b].second;
    const float f = (float)frac;
    float shift[3]{};
    if (e0) fork::cam_smooth::path_offset(e0->data(), e1->data(), e2->data(), F1 - 1.0, F1, F1 + 1.0, f, shift);
    for (int i = 0; i < 3; i++) {
        const float r1 = (*e1)[i], r2 = (*e2)[i];
        if (!(std::fabs(r2 - r1) <= kCut) || (e0 && !(std::fabs(r1 - (*e0)[i]) <= kCut))) return false;
        float c = r1 + f * (r2 - r1);
        // Ratio and morph pictures already placed the skeleton on the line
        // between frame ends. Apply only the curve's residual to those.
        const float base = frameBlend ? c : sa[i] + p.f * (sb[i] - sa[i]);
        c += shift[i];
        // A physical carrier follows its sampled arc. Frame-based skeletons
        // need the midpoint restored; step-based ones already have it.
        d[i] = physical ? (sa[i] + p.f * (sb[i] - sa[i])) - base : c - base;
        if (!(std::fabs(d[i]) <= kCut)) return false;
    }
    return true;
}

// all joints of a drawn block moved by d
inline void apply(const float d[3], uint32_t* out, uint32_t n) {
    using interp::joints::f_word;
    using interp::joints::word_f;
    for (uint32_t j = 0; j < n; j++) {
        uint32_t* m = out + 12 * j;
        m[3] = f_word(word_f(m[3]) + d[0]);
        m[7] = f_word(word_f(m[7]) + d[1]);
        m[11] = f_word(word_f(m[11]) + d[2]);
    }
}

}  // namespace fork::link_root
