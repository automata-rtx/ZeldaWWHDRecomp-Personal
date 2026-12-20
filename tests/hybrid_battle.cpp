// tests/hybrid_battle.ps1 extracts the five bodies, three initializers and
// posMoveFromFootPos's gravity through position write. Supply checked inputs,
// animation samples and services separately from the free-motion oracle.
#define GABI_GAME_BUILD 1
#include "d/actor/d_a_player_main_03.h"
#include "d/actor/d_a_player_main_07.h"
#include "d/actor/d_a_player_main_08.h"
#include "d/actor/d_a_player_terrain_hybrid.h"
#include "d/actor/d_a_player_t60.h"
#include "hybrid_reference.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <string_view>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

float wwhd_t60_dt;
u32 wwhd_fork_hit_stop_steps;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
static unsigned mode = 1;
static std::string_view fault;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" void ppc_trap(Cpu*, uint32_t) { std::abort(); }

struct BattleFixture : daPy_lk_c { void move(); };
static const daPy_lk_c* s_forkHopPlayer;
static u32 s_forkHopStep;
static int cuts, landings, poses, parries, sounds, actions;
static bool parryReady, accept, ended;
BOOL daPy_lk_c::checkHeavyStateOn() { return false; }
BOOL daPy_lk_c::changeLandProc(float) { ++landings; mCurProc = 0x25; return true; }
BOOL daPy_lk_c::commonProcInit(int proc) { ++actions; mCurProc = proc; return true; }
BOOL daPy_lk_c::setSingleMoveAnime(int a,float,float,int,float) {
    if (a == Link07::ANM_JMPEDS) ++poses;
    return true;
}
void daPy_lk_c::setFallVoice() {}
void daPy_lk_c::setTextureAnime(u32,int) {}
void daPy_lk_c::resetSeAnime() {}
void daPy_lk_c::setBlurPosResource(u16) {}
void daPy_lk_c::setExtraFinishCutAtParam(u8) { ++cuts; }
u32 daPy_lk_c::seStartSwordCut(u32) { ++sounds; return 0; }
void Link08_setSpecialBattle(daPy_lk_c*,s32) {}
BOOL Link08_changeSpecialBattle(daPy_lk_c* p) {
    ++parries;
    if (!accept) return false;
    p->mCurProc = 0x62;
    p->mNormalSpeed = 0;
    p->speed.y = 70;
    p->gravity = -9;
    return true;
}
void Link08_setShapeAngleToAtnActor(daPy_lk_c*) {}
void Link08_setSingleMoveAnime(daPy_lk_c*,u32,float,float,s32,float) {}
void Link08_setTextureAnime(daPy_lk_c*,u32,s32) {}
void Link08_setFallVoice(daPy_lk_c*) {}
BOOL Link08_changeLandProc(daPy_lk_c* p,float f) { return p->changeLandProc(f); }
#define PORT_LINK_MOVE(p) (p)
#define LK_mAcchChkGroundHit() mAcch.ChkGroundHit()
#define LK_voiceStart(...) ((void)0)
#define lk_checkNormalSwordEquip() true
#define lk_swordAnim_changeBckOnly(...) ((void)0)
#define dComIfGp_onPlayerStatus0_l(...) ((void)0)
#define lk_startShockUp() ((void)0)
#define lk_cutf_setFrame(...) ((void)0)
#define lk_xyz_copy(a,b) (*(a) = *(b))
#define lkT60_endRate(...) (ended ? 0.f : 1.f)
#define lk07_perFrame() t60::tick30()
#define lk08_perFrame() t60::first_step()
#define lk08_countHeld(...) false
#define lk08_counted(...) ((void)0)
#define dComIfGp_getDoStatus() (parryReady ? 0x1A : 0)
#define lk07_share(a,b) ((b)/2)
#define lk08_share(a,b) ((b)/2)
#define cLib_addCalcAngleS(a,b,...) ((void)(b))
#define cLib_targetAngleY(...) 0
#define cM_atan2s(...) 0
#define cM_ssin(a) ((float)(a))
#undef LKT60_CHASE_S
#define LKT60_CHASE_S(...) std::abort()
#include "battle.inc"

#undef assert
#define assert(test) do { if (!(test)) { std::fprintf(stderr, "Failed: %s\n", #test); std::exit(1); } } while (false)

static auto* p = gabi::at<BattleFixture>(0x10000000);
static void step(int phase) {
    ++wwhd_t60_step_counter;
    wwhd_t60_steps = 2;
    wwhd_t60_stepk = 1 + (phase & 1);
    wwhd_t60_first = !(phase & 1);
    wwhd_t60_tick30 = phase & 1;
    wwhd_t60_dt = .5f;
}
static void start(int proc, float speed, float g) {
    static u32 id;
    std::memset(static_cast<void*>(p), 0, sizeof(*p));
    p->mBsPcId = ++id;
    p->mCurProc = proc;
    p->speed.y = speed;
    p->gravity = g;
    p->mNormalSpeed = 8;
    p->maxFallSpeed = -175;
    p->mProcVar6 = 1;
    p->m35A0 = 3;
    cuts = landings = poses = parries = sounds = actions = 0;
    ended = parryReady = accept = false;
    lkT60_posAddReset();
}
static void body() {
    switch (int(p->mCurProc)) {
    case 0x5d: p->procBtJump(); break;
    case 0x5e: p->procBtJumpCut(); break;
    case 0x61: p->procBtRollCut(); break;
    case 0x62: p->procBtVerticalJump(); break;
    case 0x49: p->procCutExMJ(); break;
    default: std::abort();
    }
}
static void move() {
    p->speed.z = p->mNormalSpeed;
    p->move();
}
struct Path { int proc; float v, g, nextG; int ticks; };
static const Path paths[] = {
    {0x5d, 5.f * std::sqrt(12.f), -5, 0, 3}, // minimum target height, 30
    {0x5d, 20, -5, 0, 4},                    // equality at tick 3
    {0x5e, 32.5f, -3.75f, -3.75f, 8},
    {0x61, 40, -4, -3.5f, 10},
    {0x62, 70, -9, -7, 6},
    {0x49, 29, -5, -1.7f, 5}
};
static void checkDecision(Path a, bool due) {
    assert(p->gravity == (due ? a.nextG : a.g));
    assert(poses == (due && a.proc == 0x5e));
    assert(cuts == (due && (a.proc == 0x5d || a.proc == 0x62)));
    assert(actions == cuts);
    assert(p->mCurProc == a.proc + cuts);
    assert(!landings && !parries);
}
static double maxY, maxV;
static void sample(hybridReference::Vertical ref) {
    double dy = std::abs(double(p->current.pos.y) - ref.position);
    double dv = std::abs(double(p->speed.y) - ref.velocity);
    maxY = std::max(maxY, dy);
    maxV = std::max(maxV, dv);
    // sqrt launch and decimal gravity: measured maxima 3.10e-6 and
    // 1.20e-7. One float ulp at 32 height and 1 speed respectively.
    assert(dy <= 0x1p-18 && dv <= 0x1p-23);
}
static void uninterrupted(Path a, int phase) {
    start(a.proc, a.v, a.g);
    const float limit = -a.g * (a.proc == 0x62 ? 2 : 1);
    assert(a.v + a.g * (a.ticks-1) >= limit && a.v + a.g * a.ticks < limit);
    const auto end = hybridReference::semiImplicitArc(0,a.v,a.g,-175,a.ticks);
    for (int i = 0; i < 2*a.ticks + 2; ++i) {
        step(phase+i);
        // Start at the launch, after a closing parry has split the XZ move.
        if (!i && phase) hybridLink::remainder.begin(p);
        if (fault == "early" && a.proc == 0x61) hybridLink::battle.halfway = false;
        if (fault == "late" && phase && a.proc == 0x62 && i == 2*a.ticks)
            hybridLink::battle.actor = nullptr; // scheduler-only gate
        if (i && i <= 2*a.ticks) body();
        checkDecision(a, i >= 2*a.ticks);
        if (a.proc == 0x5d) assert(p->mProcVar0 == std::min(i/2,a.ticks));
        move();
        const double t = .5*(i+1);
        sample(t <= a.ticks ? hybridReference::semiImplicitArc(0,a.v,a.g,-175,t)
            : hybridReference::semiImplicitArc(end.position, a.proc == 0x5d ? 0 : end.velocity,
                                                a.nextG,-175,t-a.ticks));
        assert(p->current.pos.z == 8 * (a.proc == 0x5d ? std::min(t,double(a.ticks)) : t));
    }
}
static void interrupt(Path a, int phase) {
    start(a.proc,a.v,a.g);
    step(phase);
    if (phase) hybridLink::remainder.begin(p);
    move();
    step(phase+1);
    const float y = p->current.pos.y;
    p->speed.y = 1; // below all five thresholds for this decision only
    if (fault == "lost") hybridLink::battle.velocity = 1;
    body();
    checkDecision(a,true);
    move();
    sample(hybridReference::semiImplicitArc(y,a.proc == 0x5d ? 0 : 1,a.nextG,-175,.5));
    if (a.proc == 0x5d) assert(p->current.pos.z == 4);
    step(phase+2);
    p->speed.y = 50;
    if (a.proc != 0x62) body();
    assert(cuts <= 1 && poses <= 1);
    move();
    assert(p->speed.y == 50 + a.nextG*.5f);
}
// The real parry predicate needs both the trigger and the status. The
// service stub models a vertical launch or a rejected request. Check that
// a successful launch wins over the finisher's gravity assignment.
static void parry(int phase, bool button, bool ready, bool allowed) {
    start(0x49,9,-5);
    step(phase);
    move();
    step(phase+1);
    p->speed.y = 1;
    p->mItemTrigger = button;
    parryReady = ready;
    accept = allowed;
    body();
    assert(parries == (button && ready));
    const bool launch = parries && allowed;
    assert(p->mCurProc == (launch ? 0x62 : 0x49));
    assert(p->gravity == (launch ? -9.f : parries ? -5.f : -1.7f));
    if (launch) {
        const float z = p->current.pos.z, y = p->current.pos.y;
        if (fault == "rewind") hybridLink::remainder = {};
        move();
        assert(p->current.pos.z == z);
        sample(hybridReference::semiImplicitArc(y,70,-9,-175,.5));
        p->mItemTrigger = 0;
        for (int n = 1; n <= 12; ++n) {
            step(phase+1+n);
            body();
            assert(cuts == (n == 12) && parries == 1);
            if (n < 12) move();
        }
    } else {
        assert(!hybridLink::remainder.active(p));
    }
}

static void rollAndRelaunch(int phase) {
    start(0x60,0,0);
    step(phase);
    p->mNormalSpeed = 0;
    move();
    step(phase+1);
    p->procBtRollCut_init(&p->m370C);
    move();
    assert(p->current.pos.z == 10 && p->current.pos.y == 18.5f);
    assert(sounds == 1 && cuts == 1 && (p->resetFlg0() & 3) == 3);
    step(phase+2);
    body();
    move();
    assert(p->current.pos.y == 36 && p->current.pos.z == 20);
    assert(sounds == 1 && cuts == 1);

    start(0x5d,20,-5);
    for (int n=0; n<=5; ++n) {
        step(phase+n);
        if (n == 1) p->speed.y = 10;
        if (n) body();
        assert(p->mProcVar0 == n/2);
        assert(cuts == (n == 5));
        move();
    }
    // Reach the cap in the second half, then in the first half.
    for (float v : {-172.f,-174.f}) {
        start(0x61,v,-3.5f);
        for (int n=0; n<4; ++n) {
            step(phase+n);
            body();
            move();
            sample(hybridReference::semiImplicitArc(0,v,-3.5,-175,(n+1)*.5));
        }
    }
}

static void contacts(int phase) {
    // Synthetic checked floor. The descending segment goes from 7 to
    // 3.5. Only supply ground when the segment actually reaches it.
    // This tests priority in the procedure, not the Acch flag handoff.
    for (float floor : {3.f,3.5f,4.f}) {
        start(0x5e,-4,-4);
        p->mProcVar6 = 2;
        p->current.pos.y = 7;
        step(phase);
        move();
        assert(p->current.pos.y == 3.5f && p->speed.y == -6);
        if (p->current.pos.y <= floor) {
            p->current.pos.y = floor;
            p->speed.y = 0;
            p->mAcch.m_flags = dBgS_Acch::GROUND_HIT;
        }
        step(phase+1);
        body();
        assert(landings == (floor >= 3.5f) && !cuts);
    }
    for (int proc : {0x5d,0x5e,0x61,0x62,0x49}) {
        start(proc,20,-5);
        step(phase);
        move();
        step(phase+1);
        ended = true;
        p->speed.y = 0;
        p->mAcch.m_flags = dBgS_Acch::GROUND_HIT;
        p->mItemTrigger = 1;
        parryReady = true;
        body();
        assert(landings == 1 && !parries && !cuts && !poses && p->gravity == -5);
    }
    // Equality, cancelled crossing, new impulse, then an independent
    // re-entry in the same slot. No queued cut can survive any of them.
    start(0x62,22.5f,-9);
    step(phase);
    move();
    step(phase+1);
    body();
    assert(p->speed.y == 18 && !cuts);
    move();
    step(phase+2);
    p->speed.y = 70;
    body();
    assert(!cuts);
    move();
    step(phase+3);
    p->gravity = -34;
    body();
    assert(cuts == 1 && p->gravity == -7);
    start(0x62,70,-9);
    assert(!hybridLink::battle.previous(p));
    body();
    assert(!cuts);
    step(phase+4);
    move();
    step(phase+5);
    assert(hybridLink::battle.previous(p));
    p->mBsPcId = p->mBsPcId + 1;
    assert(!hybridLink::battle.previous(p));
    p->mBsPcId = p->mBsPcId - 1;
    step(phase+6);
    assert(!hybridLink::battle.previous(p));
}

static void bypass() {
    start(0x61,4,-4);
    step(0);
    move();
    step(1);
    assert(!hybridLink::battleThreshold(p,true));
    for (unsigned m : {0u,2u}) {
        mode = m;
        assert(hybridLink::battleThreshold(p,true));
        assert(!hybridLink::battleThreshold(p,false));
    }
    mode = 1;
    wwhd_t60_dt = 1;
    assert(hybridLink::battleThreshold(p,true));
}

static void window(int phase) {
    start(0x5e,0,0);
    p->mProcVar6 = 0;
    for (int i=0; i<11; ++i) {
        step(phase+i);
        p->mFrameCtrlUnder[0].setFrame(2.f + i*.5f);
        p->setResetFlg0(0);
        body();
        const bool open = i >= 1 && i < 9;
        assert(bool(p->resetFlg0() & 2) == open);
        assert(bool(p->resetFlg0() & 1) == (i == 1));
        p->mNoResetFlg0 = open ? 0x40 : 0; // collision consumer
    }
    assert(sounds == 1);
    ended = true;
    step(phase+11);
    body();
    assert(p->speed.y == 32.5f && p->gravity == -3.75f && p->mProcVar6 == 1);
    move();
    assert(p->current.pos.z == 6.25f);
    step(phase+12);
    body();
    move();
    assert(p->current.pos.y == 28.75f && p->speed.y == 28.75f);
}

int main(int argc, char** argv) {
    if (argc > 1) fault = argv[1];
    void* mem = VirtualAlloc(p,65536,MEM_RESERVE | MEM_COMMIT,PAGE_READWRITE);
    assert(mem == p);
    for (int phase : {0,1}) {
        for (Path a : paths) {
            uninterrupted(a,phase);
            interrupt(a,phase);
            assert(!sounds);
        }
        for (int bits=0; bits<8; ++bits) parry(phase,bits&1,bits&2,bits&4);
        contacts(phase);
        window(phase);
        rollAndRelaunch(phase);
    }
    bypass();
    std::printf("Battle checks passed. Max |dy| %.9g |dv| %.9g\n",maxY,maxV);
}
