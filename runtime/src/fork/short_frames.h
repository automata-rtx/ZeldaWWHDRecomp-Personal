// FORK (docs/fork/hfr-play-issues.md): a 30 Hz frame with too few passes for N runs at a smaller N, not at 1.
//
// Upstream (t60/t60.cpp pass_begin) runs a frame at N only when the pacing planned a multiple of N passes for it
// (passes % N == 0); else the whole frame is a 30 Hz frame (the "too few passes per step" fallback). A slow frame (a
// shader compiled in play, a heavy scene) plans 2 or 3 passes at N 4: that frame dropped to 30 Hz logic and back, and the
// switch of the frame's timing showed as a camera jump (a play log: 8 jumps of 1.25 - 1.75 steps and 8 repeated pictures
// in a minute, each next to a "30 Hz now: too few passes" line).
//
// Here such a frame runs at the largest N' < N (at least 2) that divides its passes: 2 passes N 2, 3 passes N 3, 6
// passes N 3. Upstream's own rule for 90 fps drawn at 60 (fit_n: N 3 at 2 or 4 passes runs N 2) is the same idea for one
// case. The decomp's converted code runs at any N of 1 - 4 per frame (dt = 1 / N of the frame). Passes that no N' >= 2
// divides (5, 7) still fall back to 30 Hz.
//
// Switch: WWHD_FORK_SHORT_FRAMES (default 1; 0: upstream's 30 Hz fallback).
#pragma once
#include <cstdlib>

namespace fork::short_frames {

inline bool on() {
    static const bool v = [] {
        const char* e = std::getenv("WWHD_FORK_SHORT_FRAMES");
        return !e || std::atoi(e) != 0;
    }();
    return v;
}

// want: the N upstream chose for the frame (after its own fit); passes: the frame's passes. Returns the N to run.
inline int fit(int want, int passes) {
    if (!on() || want <= 1 || passes < 2 || (passes >= want && passes % want == 0)) return want;
    for (int n = want - 1; n >= 2; n--)
        if (passes >= n && passes % n == 0) return n;
    return want;  // (none: upstream's fallback)
}

}  // namespace fork::short_frames
