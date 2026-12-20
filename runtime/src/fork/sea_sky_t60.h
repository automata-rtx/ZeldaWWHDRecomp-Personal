// FORK: sea and sky under true logic (docs/fork/hfr-sky-sea.md#sea-and-cloud-drawing). Called from interp_fx.cpp (`// FORK:` lines).
//
// F1 (both modes, decomp fast build): the ripple ("yura") scroll's half-step shift (hook_028E93CC) identified its
//   PSMTXTrans call by the guest return address, which the decompiled setUniforms does not provide (two PSMTXTrans
//   calls): the shift never ran and the ripples moved in 30 Hz steps. The call is identified by its matrix instead
//   (the material block + 0x268: mpMaterial + 0x128 + 0x140).
// F2 (true logic): the sea grid (daSea_packet_c::fillVtxBuf, from the sea process's draw) is drawn at the world time W
//   through the draw-words history, like the converted actors' models, and frame interpolation's grid blend is left
//   out (it blended the newest step's grid from the record pass's again: uneven wave speed, a 30 Hz pulse, and the
//   grid N - 1 steps ahead of the ship drawn at W).
// F3 (true logic): Vrbox2 (the back clouds) is converted: its execute sets a whole 30 Hz frame's scroll on every step
//   and its draw adds it, N x the speed. On a pass whose step it executed, the scroll is scaled by 1 / N and the logic
//   pass's blend is left out.
// Switch: WWHD_FORK_SEA_SKY=0 restores upstream's behaviour for all three.
#pragma once
#include <cstdint>
#include <cstdlib>

#if WWHD_DECOMP
#include "t60/t60.h"
#include "t60/t60_draw.h"
extern "C" uint32_t wwhd_t60_steps;  // t60.cpp: the steps of the running 30 Hz frame (1 in a fallback frame)
#endif

namespace fork::sea_sky {
inline bool on() {
    static const bool v = [] {
        const char* e = std::getenv("WWHD_FORK_SEA_SKY");
        return !e || std::atoi(e) != 0;
    }();
    return v;
}

// F1: the scroll translation's matrix in the sea material block
constexpr uint32_t kSeaMaterial = 0x274, kScrollMtx = 0x128 + 0x140;

// F2: the sea grid's draw words (the 65 x 65 height table and the grid origin min x / min z) at W
struct SeaWords {
    uint32_t tab = 0, origin = 0;
    bool tab_set = false, origin_set = false;
};
// true: the sea is drawn aligned (skip frame interpolation's grid blend); call sea_end after the fill
inline bool sea_begin(uint32_t tab, uint32_t origin, uint32_t cells, SeaWords& s) {
#if WWHD_DECOMP
    if (!on()) return false;
    const uint32_t proc = t60::draw::drawing();
    if (!t60::draw::words_owns(proc)) return false;
    s.tab = tab, s.origin = origin;
    s.tab_set = t60::draw::words_begin(proc, tab, cells, 1);
    s.origin_set = t60::draw::words_begin(proc, origin, 2, 1);
    return true;
#else
    (void)tab, (void)origin, (void)cells, (void)s;
    return false;
#endif
}
inline void sea_end(const SeaWords& s) {
#if WWHD_DECOMP
    if (s.origin_set) t60::draw::words_end(s.origin);
    if (s.tab_set) t60::draw::words_end(s.tab);
#else
    (void)s;
#endif
}

// F3: the back clouds' draw on a pass whose step Vrbox2 executed: the scale for its scroll speed (0: not such a draw)
inline float cloud_step_scale(uint32_t proc) {
#if WWHD_DECOMP
    if (!on() || !t60::active() || wwhd_t60_steps < 2 || !t60::draw::stepped_this_pass(proc)) return 0.0f;
    return 1.0f / (float)wwhd_t60_steps;
#else
    (void)proc;
    return 0.0f;
#endif
}
}  // namespace fork::sea_sky
