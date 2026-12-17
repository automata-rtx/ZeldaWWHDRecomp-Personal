// SPDX-License-Identifier: MPL-2.0
// Same physical steps, different numbers of extra pictures. The fixture
// supplies a flat floor and one short sword crossing on the second step.
#pragma once
#include "hybrid_checks.h"

namespace plantDraw {
// Also exercise a camera that would cull the target only on extra pictures.
inline bool offscreen = false;
struct State {
    int queries, grounded, drops;
    bool cut;
    float y;
    bool operator==(const State&) const = default;
};

template<class Seed, class Step, class Draw, class Read>
void check(const char* id, int count, int budget, Seed seed, Step step, Draw draw, Read read) {
    // First plant is a positive control. The next batch is vulnerable to
    // being promoted by an extra picture. Also miss the same plant in X.
    for (int phase : {1, 2}) for (int route : {1, 0, 2}) {
        const int index = route ? budget : 0;
        State reference[5]{};
        for (int extra : {0, 1, 3, 2}) {
            seed(count);
            const State initial = read(index);
            hybridCheck(id, initial == State{0,0,0,false,32.f}, "bad pending setup for plant %d", index);
            for (int i = 0; i < 5; ++i) {
                const float x = i == 1 ? 8.f*index + (route == 2 ? 4.f : 0.f) : -8.f;
                // dScnPly_Draw restores the prior dt before drawing.
                mode=1;
                wwhd_t60_dt=.5f;
                step(i%2 ? phase : 3-phase, x);
                wwhd_t60_dt=1.f;
                draw();
                const auto state = read(index);
                if (!extra) reference[i] = state;
                else hybridCheck(id, state == reference[i],
                    "phase %d plant %d step %d extra %d: drops %d vs %d, Y %.1f vs %.1f, grounded %d vs %d",
                    phase,index,i,extra,state.drops,reference[i].drops,state.y,reference[i].y,
                    state.grounded,reference[i].grounded);
                hybridCheck(id, state.drops == int(state.cut) && (!state.cut || (i && route != 2)) &&
                    (route || !i || state.cut), "phase %d route %d step %d cut=%d drops=%d",
                    phase,route,i,state.cut,state.drops);
                mode=2;
                wwhd_t60_tick30=wwhd_t60_first=0;
                offscreen = extra == 2;
                for (int k=0; k<extra; ++k) draw();
                offscreen = false;
                auto after = read(index);
                hybridCheck(id, state == after,
                    "extra pictures %d, phase %d step %d: queries %d -> %d, grounded %d -> %d, Y %.1f -> %.1f",
                    extra,phase,i,state.queries,after.queries,state.grounded,after.grounded,state.y,after.y);
            }
            const auto last = read(index);
            hybridCheck(id, last.queries == count && last.grounded == count && last.y == 0.f,
                        "incomplete placement, %d/%d grounded, %d queries",last.grounded,count,last.queries);
        }
    }
}
} // namespace plantDraw
