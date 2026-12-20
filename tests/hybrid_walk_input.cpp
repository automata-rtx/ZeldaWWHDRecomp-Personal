// Compile the body and motion in independently localized units.
#define GABI_GAME_BUILD 1
#include "d/actor/d_a_player_main_03.h"
#include "d/actor/d_a_player_main_04b.h"
#include "d/actor/d_a_player_t60.h"
#include "d/actor/d_a_player_waitturn_t60.h"
#include "d/actor/d_a_player_movecos_t60.h"
#include "d/actor/d_a_player_terrain_hybrid.h"
#include "d/actor/d_a_player_walk_hybrid.h"
#include "d/actor/d_a_player_swim_hybrid.h"
#include "d/actor/d_a_player_main_05.h"
#ifndef WALK_DRIVER
#include "d/actor/d_a_player_main_02.h"
#include "d/actor/d_a_player_main_04_item.h"
#include "d/actor/d_a_player_main_07.h"
#include "d/actor/d_a_player_swimupturn_t60.h"
#include "d/actor/d_a_player_swimbob_t60.h"
#include "d/actor/d_a_player_stepdown_t60.h"
#include "d/actor/d_a_player_moveinit_t60.h"
#include "d/actor/d_a_player_atnentry_t60.h"
#include "d/actor/d_a_player_athold_t60.h"
#include "d/actor/d_a_player_bghit_t60.h"
#include "d/actor/d_a_player_footga_t60.h"
#include "d/actor/d_a_player_cut_hybrid.h"
#include "hybrid_checks.h"
#include "d/d_s_play_t60.h"
#include "hybrid_reference.h"
#include <unordered_map>
#endif
#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string_view>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

using namespace gabi;
static constexpr double unit = 6.283185307179586 / 65536;
#define cM_scos(a) ((float)std::cos((u16)(a) * unit))
#define cM_ssin(a) ((float)std::sin((u16)(a) * unit))
#define dComIfGp_event_runCheck() false
#define EXPORT extern "C" __attribute__((visibility("default")))
EXPORT void runBody(daPy_lk_c*,bool);
EXPORT void runAir(daPy_lk_c*);
static constexpr float zeroValueHD = 0;

#ifdef WALK_DRIVER
static bool blend;
#define cLib_chaseF nativeChase
#define cLib_addCalcAngleS nativeTurn
#define cLib_distanceAngleS(a,b) std::abs((int)(s16)((a)-(b)))
#define lk_checkAttentionLock(p) false
#define lk_isStartStage(...) false
BOOL daPy_lk_c::checkHeavyStateOn() { return false; }
u32 daPy_lk_c::getSlidePolygon() { return 0; }
int daPy_lk_c::getDirectionFromAngle(s16 angle) { return std::abs(int(angle)) > 0x6000 ? 1 : 0; }
void runAir(daPy_lk_c* link) { link->procAutoJump(); }
BOOL daPy_lk_c::changeFrontWallTypeProc() { return false; }
BOOL daPy_lk_c::checkIceSlipFall() { return false; }
void daPy_lk_c::setSpeedAndAngleAtn() { std::abort(); }
void daPy_lk_c::setBlendAtnMoveAnime(float) { std::abort(); }
void daPy_lk_c::setBlendMoveAnime(float) {
    m3598 = blend ? std::clamp(2.f - 2.f*mNormalSpeed/17.f,0.f,1.f) : 0.f;
}
BOOL daPy_lk_c::checkNextMode(int) {
    if (mCurProc == 4 && mNormalSpeed > .001f) {
        mCurProc = 6;
        setBlendMoveAnime(2.4f);
        return true;
    }
    if (mCurProc == 6 && mNormalSpeed <= .001f) {
        mCurProc = 4;
        m3598 = 0;
        return true;
    }
    return false;
}
void runBody(daPy_lk_c* p,bool feet) {
    blend = feet;
    if (p->mCurProc == 4) p->procWait();
    else p->procMove();
}
#else
float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
u32 wwhd_fork_hit_stop_steps;
int wwhd_t60_scene_first = 1;
static unsigned mode = 1;
EXPORT unsigned wwhd_fork_hybrid() { return mode; }
static std::unordered_map<u32,u32> latches;
EXPORT void wwhd_t60_latch_set(u32 key,u32 value) { latches[key] = value; }
EXPORT int wwhd_t60_latch_pending(u32 key,u32 value) {
    return latches.contains(key) && latches.at(key) == value;
}
EXPORT void ppc_trap(Cpu*, uint32_t) { std::abort(); }
static double toe;
static std::string_view fault;
static u32 groundPlane;
#define dBgS_GetTriPla_l(poly) ((void)(poly),groundPlane)
#define dComIfG_Bgsp() nullptr
#define cM_atan2s(y,x) ((s16)(std::atan2(double(y),double(x))/unit))
#define std_sqrtf(x) std::sqrt(x)
BOOL LinkMotionApi::chkPolySafe(dBgS*,u32) { return groundPlane!=0; }
s32 LinkMotionApi::getGroundAngle(daPy_lk_c* link,u32 poly,s32 yaw) {
    if (fault=="slope") yaw=link->current.angle.y;
    return link->getGroundAngle(poly,yaw);
}
BOOL daPy_lk_c::checkHeavyStateOn() { return false; }
u32 daPy_lk_c::getSlidePolygon() { return 0; }
#define PORT_LINK_MOVE(p) (p)
#define lkT60_swimChaseFrame(fc) ((fc)->mFrame)
#define lk_cosOfRad(x) std::cos(x)
f64 LinkMotionApi::swimTimerRateWide(daPy_lk_c*) { return 0; }
#endif
#include "walk.inc"

#ifndef WALK_DRIVER
static auto* p = gabi::at<daPy_lk_c>(0x10000000);
static double worst;
static bool walkFailed;
static void check(double got, double expected, double tolerance, const char* field) {
    const double error = std::abs(got-expected);
    if (!(error <= tolerance)) {
        std::fprintf(stderr,"%s step %u %s %.10g expected %.10g\n",fault.empty()?"walk":fault.data(),
                     t60_step_counter(),field,got,expected);
        if (!fault.empty()) std::exit(3);
        walkFailed = true;
    }
    worst = std::max(worst,error);
}
static void start(float speed, s16 yaw=0) {
    static unsigned id;
    std::memset(static_cast<void*>(p),0,sizeof(*p));
    p->mBsPcId = ++id;
    p->mMaxNormalSpeed = 17;
    p->mNormalSpeed = p->speedF = speed;
    p->mCurProc = speed ? 6 : 4;
    p->mAcch.m_flags = dBgS_Acch::GROUND_HIT;
    p->current.angle.y = p->shape_angle.y = yaw;
    p->speed.x = speed*cM_ssin(yaw);
    p->speed.z = speed*cM_scos(yaw);
    p->mOldSpeed.copy(p->speed);
    p->maxFallSpeed = -175;
    toe = 0;
    groundPlane = 0;
    lkT60_posAddReset();
}
static void tick(int k) {
    ++wwhd_t60_step_counter;
    wwhd_t60_steps = 2;
    wwhd_t60_stepk = k+1;
    wwhd_t60_first = !k;
    wwhd_t60_tick30 = k;
    wwhd_t60_dt = .5f;
    if (!k) gabi::store<u32>(0x101ff558,t60_step_counter());
}
static void step(int k,float stick,s16 target,bool feet=false,bool held=false) {
    tick(k);
    p->mStickDistance = stick;
    p->mMoveTargetAngleY = target;
    if (!held) runBody(p,feet);
    assert(t60::dt()==.5f);
    p->posMoveFromFootPos();
}
// At full stick the HD turn moves a fifth of the signed distance,
// bounded by 100 and 3000. Integrate the resulting velocity change
// analytically in original frame units. This oracle has no player state.
static void route(bool feet) {
    start(3,32000);
    double x = 0, z = 0, normal = 3;
    int yaw = 32000;
    double vx = normal*std::sin(unit*yaw), vz = normal*std::cos(unit*yaw);
    for (int frame=0;frame<60;++frame) {
        const int change = frame%4 < 2 ? 4000 : -4000;
        const s16 goal = (s16)(yaw+change);
        const bool brake = frame%9>=6;
        const int turn = brake ? 0 : change/5;
        const double next = brake ? normal-2.5 : std::min(17.,normal + 3.5*std::cos(unit*(change-turn)));
        toe = 5 + frame%4;
        const double weight = feet ? std::clamp(2-next/8.5,0.,1.) : 0;
        const double forward = next*(1-weight) + toe*weight;
        const double nx = forward*std::sin(unit*(yaw+turn)), nz = forward*std::cos(unit*(yaw+turn));
        for (int k=0;k<2;k++) {
            step(k,brake?0:1,goal,feet);
            const double t = (k+1)*.5, coeff = t*(t+1)/2;
            check(p->mNormalSpeed,normal+(next-normal)*t,3e-6,"normal");
            check(p->current.angle.y,(s16)(yaw+int(t*turn)),0,"heading");
            check(p->shape_angle.y,p->current.angle.y,0,"shape");
            check(p->speed.x,vx+(nx-vx)*t,5e-6,"vx");
            check(p->speed.z,vz+(nz-vz)*t,5e-6,"vz");
            // Accumulate the analytic path independently. Below 1024 a
            // position write rounds by at most 2^-15. Include up to 5e-6
            // per step for the single-precision trig and velocity products.
            const double tolerance = (frame+1)*(0x1p-15+5e-6);
            check(p->current.pos.x,x+vx*t+(nx-vx)*coeff,tolerance,"x");
            check(p->current.pos.z,z+vz*t+(nz-vz)*coeff,tolerance,"z");
        }
        x += nx;
        z += nz;
        vx=nx; vz=nz; normal=next; yaw=(s16)(yaw+turn);
    }
}
static void changes() {
    start(8);
    step(0,1,0);
    check(p->mNormalSpeed,9.75,0,"accelerate");
    check(p->current.pos.z,5.3125,0,"early move");
    step(1,fault=="held"?1:0,0);
    check(p->mNormalSpeed,8.5,0,"late brake");
    if (fault=="whole") p->current.pos.z=p->speed.z;
    check(p->current.pos.z,9.25,0,"late move");
    start(10);
    step(0,0,0);
    check(p->mNormalSpeed,8.75,0,"early brake");
    step(1,1,fault=="steer"?0:10000);
    check(p->current.angle.y,1000,0,"late steer");
    const double end = 8.75 + 3.5*std::cos(unit*8000);
    check(p->current.pos.x,.375*end*std::sin(unit*2000),1e-6,"late lateral");
    start(10);
    step(0,1,0);
    // Rigid barrier at z=5 clips the first half. It is gone before
    // release. The surviving displacement starts at the actual clip.
    if (fault!="clip") p->current.pos.z = 5;
    step(1,0,0);
    check(p->current.pos.z,5+11.75/2-.375*2.5,0,"clip");
    start(0);
    step(0,0,0);
    step(1,1,0);
    check(p->current.pos.z,1.3125,0,"late entry");
    start(0);
    step(0,1,0);
    step(1,0,0,false,true);
    check(p->mNormalSpeed,.875,0,"entry release");
    start(8);
    step(0,1,0);
    p->mNormalSpeed=4;
    step(1,1,0);
    check(p->mNormalSpeed,5.75,0,"external speed");
    start(1);
    toe=6;
    step(0,0,13000,true);
    check(p->current.pos.z,0,0,"terminal stop");
    step(1,0,0,true);
    check(p->current.pos.z,0,0,"stationary");
    check(p->mCurProc,4,0,"wait");
    start(12);
    step(0,1,0);
    p->mAcch.m_flags = dBgS_Acch::GROUND_HIT | dBgS_Acch::WALL_HIT;
    p->current.pos.z=4;
    p->mNormalSpeed=0;
    step(1,0,0);
    check(p->current.pos.z,4,0,"wall stop");
    start(8);
    step(0,1,0);
    p->mCurProc=0x0a;
    p->speed.y=19;
    p->gravity=-3;
    step(1,0,0,false,true);
    check(p->current.pos.y,8.375,0,"launch");
    check(p->speed.y,17.5,0,"vertical velocity");
    step(0,0,0,false,true);
    check(p->current.pos.y,16,0,"jump");
}
// An unchanged late input still owns its next half. Force both signed
// wraps at run speed, then hold through a second full turn. At lower
// speeds change the toe sample after committing the late chord.
static void continuedTurns() {
    for (int phase : {0,1}) for (int sign : {-1,1}) for (bool feet : {false,true}) {
        int yaw=sign*32000;
        const s16 target=(s16)(yaw+sign*10000);
        double normal=feet ? 9 : 17;
        start(normal,yaw);
        toe=6;
        if (phase) step(0,1,yaw,feet);
        double x=p->current.pos.x, z=p->current.pos.z, vx=p->speed.x, vz=p->speed.z;
        normal=p->mNormalSpeed;
        for (int turn : {2000,1600}) {
            const int nextYaw=yaw+sign*turn;
            const double next=std::min(17.,normal+3.5*std::cos(unit*turn*4));
            const double weight=feet ? std::clamp(2-next/8.5,0.,1.) : 0;
            const double speed=next*(1-weight)+6*weight;
            const double nx=speed*std::sin(unit*nextYaw), nz=speed*std::cos(unit*nextYaw);
            for (int half : {0,1}) {
                toe=phase && half ? 8 : 6;
                if (phase && half && fault=="recompute") hybridLink::wwhd_fork_walk()->partial=false;
                step(phase^half,1,target,feet);
                if (phase && half && fault=="short") p->current.pos.x=p->current.pos.x-(nx-vx)/8;
                const double t=(half+1)*.5, coeff=t*(t+1)/2;
                check(p->current.angle.y,(s16)(yaw+sign*turn*(half+1)/2),0,"continued yaw");
                check(p->shape_angle.y,p->current.angle.y,0,"continued shape");
                check(p->mNormalSpeed,normal+t*(next-normal),3e-6,"continued speed");
                // As in route(), plus four position writes below 64.
                check(p->speed.x,vx+t*(nx-vx),5e-6,"continued vx");
                check(p->speed.z,vz+t*(nz-vz),5e-6,"continued vz");
                check(p->current.pos.x,x+vx*t+(nx-vx)*coeff,2*5e-6+4*0x1p-19,"continued x");
                check(p->current.pos.z,z+vz*t+(nz-vz)*coeff,2*5e-6+4*0x1p-19,"continued z");
            }
            x+=nx; z+=nz; vx=nx; vz=nz; normal=next; yaw=nextYaw;
        }
    }
    for (int phase : {0,1}) for (int change=0;change<5;++change) {
        start(17);
        if (phase) step(0,1,0);
        step(phase,1,10000);
        if (change==0) p->mBsPcId=p->mBsPcId+1;
        if (change==1) wwhd_t60_step_counter+=2;
        if (change==2) p->mNormalSpeed=12;
        if (change==3) p->current.angle.y=1100;
        step(!phase,change==4?0:1,10000);
        check(p->current.angle.y,change==4 ? 1000 : change==3 ? 1990 : 1900,0,"invalidated turn");
        if (change==4) check(p->mNormalSpeed,15.75,0,"turn release");
    }
}
// The halfway pose and the actual toe displacement point to opposite
// sides of the contour. Only the uphill chord pays the 0.85 penalty.
static void slopeTurns() {
    for (int phase : {0,1}) for (int sign : {-1,1}) {
        const int from=0x4000-sign*1500, to=from+sign*2000;
        start(9,from);
        groundPlane=0x1000c000;
        auto* plane=player02::plane(groundPlane);
        plane->mNormal.x=0;
        plane->mNormal.y=.8f;
        plane->mNormal.z=.6f;
        toe=6;
        if (phase) step(0,1,from,true);
        const double x=p->current.pos.x, z=p->current.pos.z, vx=p->speed.x, vz=p->speed.z;
        const double next=p->mNormalSpeed+3.5*std::cos(unit*8000);
        const double weight=2-next/8.5;
        const double pitch=std::atan(.75*std::cos(unit*to));
        const double forward=(next*(1-weight)+6*weight)*std::cos(std::trunc(pitch/unit)*unit)*(sign>0?.85:1.);
        const double nx=forward*std::sin(unit*to), nz=forward*std::cos(unit*to);
        for (int half : {0,1}) {
            if (phase && half) toe=8;
            step(phase^half,1,from+sign*10000,true);
            const double t=(half+1)*.5, u=t*(t+1)/2;
            check(p->current.angle.y,from+sign*2000*t,0,"slope turn");
            // Same trig and velocity rounding as route(), below 16 units.
            check(p->speed.x,vx+(nx-vx)*t,5e-6,"slope vx");
            check(p->speed.z,vz+(nz-vz)*t,5e-6,"slope vz");
            check(p->current.pos.x,x+vx*t+(nx-vx)*u,5e-6+2*0x1p-20,"slope x");
            check(p->current.pos.z,z+vz*t+(nz-vz)*u,5e-6+2*0x1p-20,"slope z");
        }
    }
}
#include "hybrid_hop.h"

static void roofChecks() {
    for (int phase : {0,1}) for (float initial : {14.f,16.875f}) for (bool interrupted : {false,true}) {
        start(initial);
        p->mCurProc=0x24;
        p->mProcVar0=-1;
        p->mAcch.m_flags=0;
        p->speed.y=8;
        tick(phase);
        runAir(p);
        p->posMoveFromFootPos();
        const double mid=std::min(17.,initial+.2), first=.5*initial+.75*(mid-initial);
        check(p->current.pos.z,first,0x1p-20,"roof approach");
        // Supply a vertical clip. A separate interruption can replace
        // horizontal speed, in which case the old chase is no longer owed.
        p->current.pos.y=3;
        p->speed.y=0;
        p->mAcch.m_flags=dBgS_Acch::ROOF_HIT;
        lkT60Bg::midpoint.checked(p,lkT60_frameTag(),0,0,false);
        if (interrupted) p->mNormalSpeed=12;
        tick(!phase);
        const bool taken=lkT60Bg::decisionBegin(p,lkT60_frameTag());
        check(taken,!phase,0,"roof sample");
        runAir(p);
        lkT60Bg::end(p->mAcch.m_flags,p->mAcchCir[0].m_flags,p->mAcchCir[1].m_flags,p->mAcchCir[2].m_flags);
        if (fault=="roof" && taken) hybridLink::wwhd_fork_air_control()->correction=0;
        p->posMoveFromFootPos();
        const double end=std::min(17.,initial+.4);
        check(p->speed.z,interrupted?12.2:end,0x1p-20,"roof velocity");
        check(p->current.pos.z,interrupted?first+6.15:end,3*0x1p-20,"roof travel");
        check(p->current.pos.y,3,0,"roof height");
    }
}

static void airChecks() {
    for (int phase : {0,1}) for (float stick : {0.f,1.f}) {
        start(17);
        p->mAcch.m_flags=0;
        p->gravity=-2.5f;
        p->procAutoJump_init();
        assert(p->mCurProc==0x24 && p->mProcVar0==-1);
        // The entry body is held. Seed the first live chase from the
        // native launch velocity. No root motion, wind, water or ground.
        const double initial=p->mNormalSpeed, vy=p->speed.y;
        p->mStickDistance=stick;
        p->mMoveTargetAngleY=-32768; // -1 never applies post-glide braking
        for (int i=0;i<26;++i) {
            tick(phase^(i&1));
            if (fault=="air-hold" && !i) p->mDemo.mDemoType=1;
            runAir(p);
            assert(t60::dt()==.5f);
            p->posMoveFromFootPos();
            if (fault=="air-chord" && !i) p->current.pos.z=p->speed.z*.5f;
            const double t=(i+1)*.5;
            const auto forward=hybridReference::semiImplicitArc(0,-initial,-.4f,-17,t);
            const auto vertical=hybridReference::semiImplicitArc(0,vy,-2.5,-175,t);
            // Speed below 17 rounds by <=2^-20 per addition. Position
            // stays below 256 (half ulp 2^-17), plus one move rounding.
            const double error=(i+1)*0x1p-20;
            check(p->speed.z,-forward.velocity,error,"air velocity");
            check(p->mNormalSpeed,p->speed.z,0,"air speed publication");
            check(p->current.pos.z,-forward.position,t*error+(i+1)*(0x1p-17+0x1p-20),"air distance");
            check(p->current.pos.y,vertical.position,t*error+(i+1)*(0x1p-17+0x1p-20),"air height");
            check(p->speed.y,vertical.velocity,error,"air vertical speed");
        }
    }
    // Unconverted controls still chase once per frame. An active carry
    // cannot spend a second chase if the actor is released mid-pair.
    for (int held=0;held<3;++held) {
        start(14);
        p->mCurProc=0x24;
        p->mProcVar0=-1;
        p->mAcch.m_flags=0;
        if (held==0) mode=0;
        if (held==1) p->mActorKeepGrab.mActor=shipActor;
        if (held==2) p->mDemo.mDemoType=1;
        tick(0); runAir(p); p->posMoveFromFootPos();
        check(p->mNormalSpeed,14.4f,0,"whole air acceleration");
        p->mActorKeepGrab.mActor=nullptr;
        p->mDemo.mDemoType=0;
        tick(1); runAir(p); p->posMoveFromFootPos();
        check(p->current.pos.z,14.4f,0,"whole air travel");
        mode=1;
    }
    for (int phase : {0,1}) for (int change=0;change<3;++change) {
        start(14);
        p->mCurProc=0x24;
        p->mAcch.m_flags=0;
        p->mProcVar0=0;
        p->mStickDistance=1;
        tick(phase); runAir(p); p->posMoveFromFootPos();
        const double z=p->current.pos.z;
        if (change==0) p->mMoveTargetAngleY=-32768;
        if (change==1) p->mNormalSpeed=12;
        if (change==2) p->mStickDistance=0;
        const double startSpeed=p->mNormalSpeed;
        const double dv=change==0 ? -.8f : change==1 ? .4f : -.08f;
        tick(!phase); runAir(p); p->posMoveFromFootPos();
        check(p->speed.z,startSpeed+.5*dv,0x1p-20,"air redirect");
        check(p->current.pos.z,z+.5*startSpeed+.375*dv,3*0x1p-20,"air redirect travel");
    }
}

__attribute__((visibility("default"))) int main(int argc,char** argv) {
    if (argc>1) fault = argv[1];
    assert(VirtualAlloc(p,65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)==p);
    void* counters = gabi::at<u8>(0x101f0000);
    assert(VirtualAlloc(counters,65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)==counters);
    void* timers = gabi::at<u8>(0x101e0000);
    assert(VirtualAlloc(timers,65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)==timers);
    start(0);
    step(0,1,0);
    check(p->current.pos.z,1.3125,0,"entry");
    step(1,1,0,false,true);
    check(p->mNormalSpeed,3.5,0,"held entry");
    changes();
    continuedTurns();
    slopeTurns();
    airChecks();
    roofChecks();
    route(false);
    route(true);
    mode=0;
    start(8);
    step(0,1,0);
    check(p->mNormalSpeed,11.5,0,"legacy");
    step(1,0,0);
    check(p->mNormalSpeed,11.5,0,"legacy hold");
    std::printf("Walk max error %.9g\n",worst);
    mode=1;
    hopChecks();
    swimChecks();
    if (walkFailed) {
        hybridResults();
        return 1;
    }
    return hybridResults();
}
#endif
