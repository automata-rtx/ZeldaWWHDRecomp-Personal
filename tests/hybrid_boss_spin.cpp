// Isolated Link procedures. Play J3D, execute, then consume the window
// flags in the same order as Link's collision setup. No game data.
#include "d/actor/d_a_player_main_08.h"
#include "d/actor/d_a_player_terrain_hybrid.h"
#include "d/actor/d_a_player_t60.h"
#include "j3d_animation_t60.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
u32 wwhd_fork_hit_stop_steps;
static unsigned mode;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" void ppc_trap(Cpu*, u32) { std::abort(); }
extern "C" void gmem_stack_fresh(u32,u32,u32) { std::abort(); } // no wall check on flat ground
using gabi::fmuls_ppc;
using gabi::fadds_ppc;
using gabi::fsubs_ppc;
constexpr float l_frameEpsilon = .001f, zeroValueHD = 0;
static double J3DFrameCtrl_fmod(double a,double b) { return std::fmod(a,b); }
struct Playback : J3DFrameCtrl { void update(); };
static auto* p = gabi::at<daPy_lk_c>(0x10000000);
static int voices, swings;
static bool cancel;
u32 daPy_lk_c::seStartSwordCut(u32) { ++swings; return 0; }
u32 daPy_lk_c::seStartMapInfo(u32 id) {
    if (id == Link08::JA_SE_LK_V_KAITEN_S) ++voices;
    return 0;
}
void daPy_lk_c::resetSeAnime() {}
BOOL daPy_lk_c::procCutRollEnd_init() { std::abort(); }
BOOL daPy_lk_c::procJumpCutLand_init() { std::abort(); }
// Supply the frame-end stop decision for straight non-looping clips.
static float lkT60_endRate(J3DFrameCtrl* fc) {
    return fc->getFrame() + fc->getRate() * (1 - t60::step()*t60::dt()) >= fc->mEnd
        ? 0.f : fc->getRate();
}
#define lkT60_pass(...) false
#define lk_checkParry(...) false
#define lk_checkCurse(...) false
#define Link08_changeCutReverseProc(...) false
#define Link08_setAtCpsSpl(...) ((void)0)
#define cLib_addCalc(...) std::abort()
#define checkFloat(...) ((void)0)
#define cM3dSDK_sqrtfHD(x) std::sqrt(x)
#define Link08_setSpecialBattle(...) ((void)0)
#define Link08_changeSpecialBattle(...) false
#define Link08_checkNextMode(...) false
#define Link08_mtxFollow_end(...) ((void)0)
#define Link08_endSmokeCallback(...) ((void)0)
#define Link08_setSingleMoveAnime(...) ((void)0)
#define Link08_setTextureAnime(...) ((void)0)
#define Link08_setShapeAngleToAtnActor(...) ((void)0)
#define Link08_setFallVoice(...) ((void)0)
#define Link08_changeLandProc(...) false
#define dComIfGp_event_runCheck() cancel
#define dBgS_LinChk_Set(...) ((void)0)
#define cBgS_LineCross(...) false
#define Link08_getTrianglePlane(...) 0u
#define Link08_procFrontRollCrash_init(...) false
#define Link08_procWait_init(...) false
#define Link08_addCalcDouble(...) 30.0
#define cLib_addCalcAngleS(...) ((void)0)
#define cM_atan2s(...) 0
#define cM_ssin(...) 0.f
#define cM_scos(...) 1.f
// Redirect the guest binding to its unmodified implementation in spin.inc.
#define cLib_chaseF spinChase
#include "spin.inc"

#undef assert
#define assert(test) do { if (!(test)) { \
    std::fprintf(stderr,"line %d: %s (proc=%d frame=%g radius=%g step=%u)\n", \
        __LINE__,#test,int(p->mCurProc),p->mFrameCtrlUnder[0].getFrame(), \
        float(p->mAtCyl.mCyl.mRadius),t60::step()); std::exit(1); } } while (false)

static void start(int proc, float frame, float speed, int end, int radius) {
    std::memset(static_cast<void*>(p),0,sizeof(*p));
    p->mCurProc = proc;
    p->mEquipItem = 0x103;
    p->m35A4 = radius;
    p->mAtCyl.mCyl.mRadius = radius/2.f;
    p->mProcVar0 = 90;
    auto& fc = p->mFrameCtrlUnder[0];
    fc.mFrame = frame;
    fc.mStart = frame;
    fc.mEnd = end;
    fc.mRate = speed;
    voices = swings = 0;
    cancel = false;
}
static void step(int i, int n) {
    ++wwhd_t60_step_counter;
    wwhd_t60_steps = n;
    wwhd_t60_stepk = 1 + i%n;
    wwhd_t60_first = i%n == 0;
    wwhd_t60_tick30 = i%n == n-1;
    wwhd_t60_dt = 1.f/n;
    p->setResetFlg0(0);
    static_cast<Playback*>(&p->mFrameCtrlUnder[0])->update();
    if (p->mCurProc == Link08::daPyProc_CUT_TURN_e) p->procCutTurn();
    else if (p->mCurProc == Link08::daPyProc_CUT_ROLL_e) p->procCutRoll();
    else if (p->mCurProc == 0x5b) p->procJumpCut();
    else p->procCutExMJ();
    if (p->resetFlg0() & 1) p->mNoResetFlg0 |= 0x40;
    if (!(p->resetFlg0() & 2)) p->mNoResetFlg0 &= ~0x40u;
}

static bool touches(float nearEdge) {
    auto& cylinder = p->mAtCyl.mCyl;
    cylinder.mHeight = 50;
    auto& sphere = p->mFanWindSph.mSph;
    sphere.mRadius = 5;
    sphere.mCenter.set(nearEdge+5,25,0);
    return cM3d_CylinderSpherePosition(&cylinder,&sphere,nullptr,nullptr);
}

static void spin(int init, int target, int n, bool hybrid) {
    mode = hybrid;
    const bool roll = init == 4;
    start(roll ? Link08::daPyProc_CUT_ROLL_e : Link08::daPyProc_CUT_TURN_e,
          init,1.2f,roll ? 6 : 21,target);
    int starts = 0, active = 0;
    for (int i=0; i<(roll ? 92 : 15)*n; ++i) {
        step(i,n);
        const int tick = i/n+1;
        // Exact animation tenths, independent of J3D rounding.
        const int frame = init*10 + (i+1)*12/n;
        // Legacy quarter steps can land one float below the exact 18.5
        // boundary. Preserve their comparison against the played pose.
        const float played = p->mFrameCtrlUnder[0].getFrame();
        const bool open = roll ? tick>=2 && tick<=91 :
                          n==4 ? played>=3 && played<18.5f : frame>=30 && frame<185;
        assert(bool(p->resetFlg0() & 2) == open);
        assert(bool(p->resetFlg0() & 1) == (open && !starts));
        starts += bool(p->resetFlg0() & 1);
        active += open;
        if (roll) {
            // Wind-up starts the same voice on the first frame.
            assert(voices == std::min(tick,91));
            assert(p->mProcVar0 == 90-std::clamp(tick-1,0,90));
        }
        if (!open) continue;
        const int elapsed = (i+1) - (roll ? n : 0);
        float growth = 18.f*elapsed/n;
        if (!hybrid && n>1) {
            // Legacy holds a first-step chase. A late first call keeps dt.
            growth = 18.f * (tick - int(roll) - (init==2 ? 1.f-1.f/n : 0.f));
        }
        const float expected = std::min(float(target),target/2.f+growth);
        const float radius = p->mAtCyl.mCyl.mRadius;
        assert(radius == expected);
        if (hybrid && n==2) {
            // Tangency is inclusive. A sphere moving out by ten per half
            // stays outside +9 growth, but a front-loaded +18 catches it.
            assert(touches(expected) && !touches(expected+.125f));
            assert(!touches(target/2.f + 10*elapsed));
        }
    }
    assert(starts == 1 && swings == !roll);
    if (roll) assert(active == 90*n);
}

static void jump(int init, int rate) {
    mode = 1;
    start(0x5b,init,rate/100.f,15,0);
    for (int i=0; i<38; ++i) {
        step(i,2);
        // Both clips clamp just below 15 until the landing procedure.
        const bool open = 200*init + (i+1)*rate >= 2600;
        assert(bool(p->resetFlg0() & 2) == open);
        assert(swings == int(open));
    }
}

static void interruptRoll() {
    mode = 1;
    for (int phase : {0,1}) {
        start(Link08::daPyProc_CUT_ROLL_e,4,1.2f,6,230);
        for (int i=0; i<4+phase; ++i) step(i,2);
        const float before = p->mAtCyl.mCyl.mRadius;
        cancel = true;
        step(4+phase,2);
        assert(!(p->resetFlg0() & 3) && !p->mProcVar0);
        assert(p->mAtCyl.mCyl.mRadius == before);
        // Reuse the player and cylinder. No pending chase may cross the restart.
        start(Link08::daPyProc_CUT_ROLL_e,4,1.2f,6,180);
        for (int i=0; i<3; ++i) step(i,2);
        assert(p->mAtCyl.mCyl.mRadius == 99 && (p->resetFlg0() & 3) == 3);
    }
}

static void flip(int threshold, int n, bool hybrid) {
    mode = hybrid;
    start(0x49,0,.9f,6,0);
    p->m35A0 = threshold;
    for (int i=0; i<5*n; ++i) {
        step(i,n);
        const bool open = (i+1)*9 >= 10*n*threshold;
        assert(bool(p->resetFlg0() & 2) == open);
        assert(bool(p->resetFlg0() & 1) == (open && i*9 < 10*n*threshold));
        // Both thresholds first pass at a midpoint. Legacy suppresses that start.
        assert(swings == int(open && (hybrid || n==1)));
    }
}

int main() {
    assert(VirtualAlloc(p,65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)==p);
    for (int target : {180,230}) for (int init : {2,5,4}) {
        spin(init,target,1,false);
        spin(init,target,2,false);
        spin(init,target,4,false);
        spin(init,target,2,true);
        spin(init,target,1,true);
    }
    interruptRoll();
    puts("PASS spin growth, activation, duration, restart, legacy and full steps");
    for (int threshold : {1,3}) {
        flip(threshold,1,false);
        flip(threshold,2,false);
        flip(threshold,2,true);
    }
    jump(1,80);
    jump(2,74);
    puts("PASS flip and jump swing starts");
}
