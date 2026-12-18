// Both Stalfos fixtures own a synthetic scene clock. Advance raw scheduling
// without executing the actor. A missed live turn must still age its history.
#pragma once
#include "d/fork_hit_clock.h"
u32 wwhd_fork_hit_stop_steps;

enum class Gap { None, Menu, HitStop, MissedLive };
static void skipPair(Gap gap = Gap::Menu) {
    if (gap==Gap::None) return;
    for (int i=0; i<2; ++i) {
        ++wwhd_t60_step_counter;
        if (gap==Gap::Menu) fork60::hit_clock::noteActorPause();
        fork60::hit_clock::finishStep(gap==Gap::HitStop);
    }
}
