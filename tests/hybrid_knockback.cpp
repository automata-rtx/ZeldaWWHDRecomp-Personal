// Synthetic hit impulses, real displacement writers and collision history.
#include "c/c_damagereaction.h"
#include "c/c_damagereaction_bounce_t60.h"
#include "c/c_damagereaction_fall_t60.h"
#include "c/c_damagereaction_posadd_t60.h"
#include "d/fork_hybrid.h"
#include <cassert>
#include <cstdio>
#include <cstring>

extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
unsigned wwhd_t60_steps = 2, wwhd_t60_first, wwhd_t60_tick30;
float wwhd_t60_dt = .5f;
unsigned mode = 1;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
static std::unordered_map<u32,u32> latches;
extern "C" void wwhd_t60_latch_set(u32 a,u32 tag) { latches[a] = tag; }
extern "C" int wwhd_t60_latch_pending(u32 a,u32 tag) { return latches.count(a) && latches[a] == tag; }
static u32 t60dr_frame() { return t60dr_frame_tag(); }
#include "flight.inc"

static void step(bool closing, unsigned frame) {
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
    for (unsigned other : {0u,2u}) {
        mode = other;
        assert(!hybrid_launch(dr,1));
        assert(hybrid_flight_share(dr,96,.125f)==12);
    }
    mode = 1;
    wwhd_t60_dt = 1;
    assert(!hybrid_launch(dr,1) && hybrid_flight_share(dr,96,.25f)==24);
    std::puts("PASS Hybrid Bokoblin and Moblin knockback, both phases, floor contact and mode gates");
}
