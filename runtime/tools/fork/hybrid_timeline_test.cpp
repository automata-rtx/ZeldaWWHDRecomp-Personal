// SPDX-License-Identifier: MPL-2.0
#include "fork/hybrid_effects.h"
#include "fork/link_root.h"
#include "fork/hybrid_clock.h"
#include <cassert>
#include <cmath>
using namespace fork::hybrid;
int main() {
    for (int cap = 60; cap <= 240; ++cap) for (int carry=0; carry<30; ++carry) {
        Clock c;
        Window w;
        c.remainder = carry;
        int64_t last = 0, lastDraw = 0;
        for (int i=0; i<32; ++i) {
            for (int k=0; k==0 || k<w.count; ++k) {
                const auto due = c.begin(1000000000, cap, k, w);
                auto start = c.dispatch(due,k,w);
                assert(lastDraw < start && start <= due);
                assert(int(w.fraction(k) > .5f) == int(k>=w.middle));
                if (k==0 || k==w.middle) {
                    assert(!last || start-last==Clock::period/2);
                    last=start;
                }
                lastDraw=c.release ? c.release : start;
                const bool after=k>=w.middle;
                const EffectTime sample(after,w.fraction(k));
                const int newest=2*i+2+int(after);
                assert(std::abs((newest-sample.newer()-1+double(sample.alpha())) -
                                (2*i+2*double(w.fraction(k)))) < 1e-5);
                assert(sample.newer() == 1);
                assert(sample.behind() >= 0 && sample.behind() <= 2.001f);
            }
        }
    }
    // A curved ride has real displacement outside the straight chord.
    // Restore it exactly once on an endpoint-blended skeleton.
    fork::link_root::State path;
    float start[]{0,0,0}, mid[]{5,3,0}, end[]{10,0,0}, d[3];
    fork::link_root::record(path,1,42,0,start);
    fork::link_root::record(path,1,42,.5,mid);
    fork::link_root::record(path,1,42,1,end);
    for (double t : {.25,.5,.75}) {
        assert(fork::link_root::offset(path,t,true,d,true));
        assert(d[0]==0 && d[1]==(t==.5 ? 3.f : 1.5f) && d[2]==0);
        assert(fork::link_root::offset(path,t,false,d,true));
        assert(d[0]==0 && d[1]==0 && d[2]==0);
    }
    assert(fork::link_root::offset(path,.5,false,d) && d[1]==-3);
    fork::link_root::record(path,1,43,1,end);
    assert(!fork::link_root::offset(path,.5,true,d,true));
    struct H { uint64_t stamp[4]; int n; } h{{8,9,6,7},10};
    assert(EffectTime::index(h,9,0)==1 && EffectTime::index(h,9,3)==2);
    assert(EffectTime::index(h,9,4)==-1 && EffectTime::index(h,10,1)==-1);
}
