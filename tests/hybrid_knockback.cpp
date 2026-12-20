// Synthetic hit impulses, real displacement writers and collision history.
#include "c/c_damagereaction.h"
#include "c/c_damagereaction_bounce_t60.h"
#include "c/c_damagereaction_fall_t60.h"
#include "c/c_damagereaction_posadd_t60.h"
#include "d/fork_hybrid.h"
#include "d/fork_hit_clock.h"
#include <cassert>
#include <cstdio>
#include <cstring>

extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
unsigned wwhd_t60_steps = 2, wwhd_t60_first, wwhd_t60_tick30;
unsigned wwhd_t60_step_counter, wwhd_fork_hit_stop_steps;
float wwhd_t60_dt = .5f;
unsigned mode = 1;
static unsigned heldActor = ~0u;
extern "C" int wwhd_t60_held(unsigned id) { return id==heldActor; }
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
static std::unordered_map<u32,u32> latches;
extern "C" void wwhd_t60_latch_set(u32 a,u32 tag) { latches[a] = tag; }
extern "C" int wwhd_t60_latch_pending(u32 a,u32 tag) { return latches.count(a) && latches[a] == tag; }
static u32 t60dr_frame() { return t60dr_frame_tag(); }
#include "flight.inc"

static void step(bool closing, unsigned frame) {
    ++wwhd_t60_step_counter;
    wwhd_t60_first = !closing;
    wwhd_t60_tick30 = closing;
    gabi::store<u32>(0x101FF558, frame);
}
// Position the enemy on a flat floor, with no wall, push or carrier.
// Use exactly representable impulses and distances.
static bool move(damagereaction* dr, int react, float floor) {
    auto* enemy = dr->mpEnemy.get();
    enemy->old.pos.copy(enemy->current.pos);
    auto& temp3 = *gabi::at<cXyz>(0x9000);
    temp3.set(0,0,0);
#include "start.inc"
#include "move.inc"
    enemy->speed.y -= 12.f * dt;
#include "end.inc"
    auto& pos = enemy->current.pos;
    auto& old = enemy->old.pos;
    const float pivot = dr->mKnockedDown ? -112.5f : 0.f;
    pos.y -= pivot;
    old.y -= pivot;
    enemy->speed.y *= .25f;
    const auto key = gabi::ea(dr);
    u32 flags = 0;
    t60drPos::wallSegBegin(key,t60dr_frame(),old,pos,enemy->speed.y,flags);
    bool hit = pos.y < floor;
    if (hit) { pos.y = floor; enemy->speed.y = 0; }
    t60drPos::wallSegEnd(key,t60dr_frame(),old,pos);
    enemy->speed.y *= 4.f;
    pos.y += pivot;
    old.y += pivot;
#include "impact.inc"
        t60drb::entry(key,enemy);
        enemy->speed.set(0,-1,0);
        t60drb::note(&dr->mBounceCount,key,enemy,false);
    }
    t60dr_fall_left(dr);
    return hit;
}

// The engine supplies the wall and corner probes, RNG and rotation.
// Exercise the actual hold writer, timer loop, pitch and movement gates.
static int corner, rolls;
static int kado_check(u32) { return corner; }
#define cM_rndF wallRandom
#define calc_mtx wallMatrix
#define MtxPosition wallPosition
static float cM_rndF(float n) { ++rolls; return n*.5f; }
static int calc_mtx() { return 0; }
static void mDoMtx_YrotS(int,int) {}
static void MtxPosition(cXyz* v,cXyz* out) { out->copy(*v); }
#define REG_F(a,b) 0.f
static int wall(damagereaction* dr, bool touch, int react=0) {
    auto address = gabi::ea(dr);
    auto& temp2 = *gabi::at<cXyz>(0xA000);
    auto& temp4 = *gabi::at<cXyz>(0xA100);
#include "wall.inc"
    }
    return react;
}
static void timers(damagereaction* dr) {
#include "count.inc"
    (void)count;
}
static void advance(damagereaction* dr) {
    timers(dr);
#include "allow.inc"
        move(dr,0,-1000);
#include "pitch.inc"
}
#undef REG_F
#undef cM_rndF
#undef calc_mtx
#undef MtxPosition
static void wallCases(damagereaction* dr, fopAc_ac_c* e, unsigned& frame) {
    auto setup=[&](bool late,int type) {
        std::memset(static_cast<void*>(dr),0,sizeof(*dr));
        std::memset(static_cast<void*>(e),0,sizeof(*e));
        dr->mpEnemy=e;
        dr->mEnemyType=type;
        e->mBsPcId=frame;
        dr->mKnockedDown=dr->mLaunched=1;
        dr->mKnockbackSpeed=80;
        e->speed.set(0,60,80);
        e->current.pos.set(0,64,0);
        corner=rolls=0;
        step(late,++frame);
        timers(dr);
    };
    for (int type : {damagereaction::TYPE_BOKOBLIN,damagereaction::TYPE_MOBLIN})
    for (bool late : {false,true}) for (int freeze : {0,1,4}) {
        setup(late,type);
        assert(wall(dr,true)==0x15 && dr->mDownTimers[0]==10 && e->speed.z==-32);
        assert(!wall(dr,true)); // no repeated bounce or refresh
        dr->mDownTimers[1]=dr->mDownTimers[2]=12;
        int firsts=0;
        for (int elapsed=1;elapsed<=20;++elapsed) {
            if (elapsed==5) {
                wwhd_t60_step_counter+=freeze;
                wwhd_fork_hit_stop_steps+=freeze;
            }
            bool closing=late ^ bool((elapsed+int(elapsed>=5)*freeze)&1);
            step(closing,closing?frame:++frame);
            firsts+=!closing;
            advance(dr);
            assert(dr->mDownTimers[0]==10-elapsed/2);
            assert(dr->mDownTimers[1]==12-firsts && dr->mDownTimers[2]==12-firsts);
            assert(dr->mFallPitchTarget==(elapsed>=18?-0x4000:0));
            assert(rolls==(elapsed>=18?4:0));
            assert(e->current.pos.z==(elapsed==20?-4.f:0.f));
        }
        assert(wallHolds.empty());
    }
    // The scene retains two steps. A held rider misses the opening,
    // then receives dt=1 at close. Resume half-rate counting from the
    // impact phase, including an opening impact with a half already paid.
    for (bool late : {false,true}) for (int start : {0,4}) for (int length : {1,3}) {
        setup(late,damagereaction::TYPE_BOKOBLIN);
        assert(wall(dr,true)==0x15);
        int elapsed=0;
        while (elapsed<20) {
            const bool closing=late ^ bool((elapsed+1)&1);
            step(closing,closing?frame:++frame);
            ++elapsed;
            if (!closing && elapsed>start && elapsed<=start+2*length) {
                heldActor=e->mBsPcId;
                step(true,frame);
                ++elapsed;
                wwhd_t60_dt=1;
            }
            advance(dr);
            assert(dr->mDownTimers[0]==10-elapsed/2);
            assert(rolls==(elapsed>=18?4:0));
            assert(e->current.pos.z==(elapsed==20?-4.f:0.f));
            heldActor=~0u;
            wwhd_t60_dt=.5f;
        }
        assert(wallHolds.empty());
    }
    // A carrier can also release on the very turn that hits the wall.
    setup(true,damagereaction::TYPE_BOKOBLIN);
    heldActor=e->mBsPcId;
    wwhd_t60_dt=1;
    assert(wall(dr,true)==0x15);
    heldActor=~0u;
    wwhd_t60_dt=.5f;
    step(false,++frame);
    timers(dr);
    assert(dr->mDownTimers[0]==10);
    step(true,frame);
    timers(dr);
    assert(dr->mDownTimers[0]==9);
    // Two elapsed steps without a hold for this process are a gap.
    heldActor=e->mBsPcId+1;
    step(false,++frame);
    step(true,frame);
    wwhd_t60_dt=1;
    timers(dr);
    assert(wallHolds.empty());
    heldActor=~0u;
    wwhd_t60_dt=.5f;
    for (int test=0;test<7;++test) {
        setup(true,damagereaction::TYPE_MOBLIN);
        if (test==0) corner=1;
        if (test==1) e->current.pos.y=50;
        if (test==2) dr->mKnockbackSpeed=30;
        if (test==3) dr->mBounceCount=1;
        if (test==4) mode=0;
        wall(dr,test!=5,test==6?1:0);
        assert(dr->mDownTimers[0]==(test==4?10:0) && wallHolds.empty());
        mode=1;
    }
    for (int test=0;test<6;++test) {
        setup(true,damagereaction::TYPE_BOKOBLIN);
        assert(wall(dr,true)==0x15);
        if (test==0) ++e->mBsPcId;
        if (test==1) ++wwhd_t60_step_counter;
        if (test==2) dr->mDownTimers[0]=3;
        if (test==3) dr->mDownTimers[0]=0;
        if (test==4) mode=0;
        if (test==5) { wwhd_t60_steps=1; wwhd_t60_dt=1; }
        step(false,++frame);
        timers(dr);
        assert(dr->mDownTimers[0]==(test==2?2:test==3?0:9));
        if (test==5) {
            wwhd_t60_steps=2; wwhd_t60_dt=.5f;
            step(false,++frame);
            timers(dr);
            assert(dr->mDownTimers[0]==9);
            dr->mDownTimers[0]=0;
            step(true,frame);
            timers(dr);
        }
        mode=1;
        assert(wallHolds.empty());
    }
}

int main() {
    assert(VirtualAlloc(PPC_MEM_BASE,0x20000,0x3000,4)==PPC_MEM_BASE);
    auto* page = PPC_MEM_BASE+0x101f0000;
    assert(VirtualAlloc(page,0x10000,0x3000,4)==page);
    auto* dr = gabi::at<damagereaction>(0x2000);
    auto* e = gabi::at<fopAc_ac_c>(0x5000);
    unsigned frame = 1;
    for (int type : {damagereaction::TYPE_BOKOBLIN,damagereaction::TYPE_MOBLIN})
    for (bool late : {true,false}) for (int vertical : {96,72,108}) {
        std::memset(static_cast<void*>(dr),0,sizeof(*dr));
        std::memset(static_cast<void*>(e),0,sizeof(*e));
        dr->mpEnemy = e;
        dr->mEnemyType = type;
        step(false,++frame);
        e->speed.set(0,-1,0);
        if (late) {
            assert(move(dr,0,0));
            step(true,frame);
        }
        dr->mLaunched = 1;
        dr->mKnockedDown = 1;
        const int horizontal = vertical == 96 ? -20 : vertical == 72 ? -7 : 100;
        dr->mKnockbackSpeed = horizontal;
        e->speed.set(0,vertical,horizontal);
        bool landed = false;
        for (int i=1; i<=50; ++i) {
            // Stock moves by v/4, then applies -12. Sum the arithmetic
            // progression from the instant of contact, independent of phase.
            const double t = i*.5;
            const double y = (vertical*t - 6*t*(t-1))*.25;
            const bool hit = move(dr,i==1 ? 1 : 0,0);
            assert(e->current.pos.z == horizontal*t*.25);
            assert(hit == (y + 112.5 < 0));
            if (hit) {
                assert(e->current.pos.y == -112.5f);
                landed = true;
                break;
            }
            assert(e->current.pos.y == y && e->speed.y == vertical-12*t);
            assert(e->speed.z == horizontal);
            if (wwhd_t60_tick30) step(false,++frame);
            else step(true,frame);
        }
        assert(landed);
    }
    // The latch for a standing stop must not mask a *new* collision.
    step(false,++frame);
    dr->mLaunched = dr->mKnockedDown = 0;
    e->current.pos.set(0,0,0);
    e->speed.set(0,-1,0);
    assert(move(dr,0,0));
    step(true,frame);
    dr->mLaunched = dr->mKnockedDown = 1;
    dr->mKnockbackSpeed = -20;
    e->speed.set(0,96,-20);
    assert(move(dr,1,126) && e->current.pos.y==13.5f);
    assert(e->speed.y == -1 && e->speed.z == 0);
    assert(!hybrid_launch(dr,0) && !hybrid_launch(dr,5));
    wallCases(dr,e,frame);
    for (unsigned other : {0u,2u}) {
        mode = other;
        assert(!hybrid_launch(dr,1));
        assert(hybrid_flight_share(dr,96,.125f)==12);
    }
    mode = 1;
    wwhd_t60_dt = 1;
    assert(!hybrid_launch(dr,1) && hybrid_flight_share(dr,96,.25f)==24);
    std::puts("PASS Hybrid Bokoblin and Moblin knockback, floor, elevated wall hold, release and mode gates");
}
