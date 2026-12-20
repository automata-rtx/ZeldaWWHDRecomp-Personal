// Isolated game paths. The fixture supplies the physical B samples,
// animation resources and action destinations. No game or renderer.
#define GABI_GAME_BUILD 1
#include "d/actor/d_a_player_main_02.h"
#include "d/actor/d_a_player_main_03.h"
#include "d/actor/d_a_player_main_08.h"
#include "d/actor/d_a_player_cut_hybrid.h"
#include "d/actor/d_a_player_terrain_hybrid.h"
#include "d/actor/d_a_player_swim_hybrid.h"
#include "d/actor/d_a_player_athold_t60.h"
#include "d/actor/d_a_player_t60.h"
#include "j3d_animation_t60.h"
#include "d/d_s_play_t60.h"
#include "hybrid_checks.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <unordered_map>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
u32 wwhd_fork_hit_stop_steps;
int wwhd_t60_scene_first = 1;
int wwhd_t60_world60;
static unsigned renewals;
extern "C" int wwhd_t60_held(unsigned id){ return id==2; }
extern "C" void wwhd_t60_hold30_request(unsigned id){ if(id!=2) std::abort(); ++renewals; }
static unsigned mode = 1;
static std::unordered_map<u32,u32> latches;
extern "C" void ppc_trap(Cpu*,u32) { std::abort(); }
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" void wwhd_t60_latch_set(u32 k,u32 v) { latches[k] = v; }
extern "C" int wwhd_t60_latch_pending(u32 k,u32 v) { return latches.contains(k) && latches.at(k)==v; }
static auto* p = gabi::at<daPy_lk_c>(0x10000000);
static std::string_view fault;
static void require(bool ok, std::string_view name, int line) {
    if (ok) return;
    if (name == fault) std::printf("Detected %s\n",name.data());
    else std::printf("Failure at %d: %s proc=%d step=%u frame=%g\n",line,name.data(),
                     int(p->mCurProc),t60_step_counter(),double(p->mFrameCtrlUnder[0].mFrame));
    std::exit(1);
}
#define CHECK(test,name) require((test),name,__LINE__)

struct Playback : J3DFrameCtrl { void update(); s32 checkPass(float); };
constexpr float l_frameEpsilon = .001f, zeroValueHD = 0;
static double J3DFrameCtrl_fmod(double a,double b) { return std::fmod(a,b); }
static void Player01_updateFrameCtrl(J3DFrameCtrl* fc) { static_cast<Playback*>(fc)->update(); }
using gabi::fmuls_ppc;
using gabi::fadds_ppc;
using gabi::fsubs_ppc;
static bool guarded, cursed, equip, event, reverse;
static u8 buttonMode;
static bool edgeB, holdB;
#define CPad_CHECK_TRIG_B(...) edgeB
#define CPad_CHECK_HOLD_B(...) holdB
#define checkShipRideUseItem(...) 0
static int starts, charges, sounds, checks, bodies, forced, spins;
static struct { u32 tag; int proc; bool valid; } s_lkT60ProcHold;
static bool lk_t60FirstExec() { return t60::dt()==1 || t60::first_step(); }
namespace LinkItemConstants { constexpr int daPyItem_SWORD_e = 0x103; }
namespace lkT60Bg {
static bool entryHideBegin(u32,u32,u32) { return false; }
static void entryHideEnd(u32,bool) {}
}
static void dispatch();
namespace gabi { static void cutDispatch(u32 obj) { CHECK(obj==gabi::ea(p),"dispatch"); dispatch(); } }
#define call_ptr(fn,obj) cutDispatch(((void)(fn),obj))
#define lkT60_midHeld(...) false
#define lkT60RootMode_held(...) ((void)0)
#define lkT60ShipRide_held(...) ((void)0)
#define lkT60_upperPlayed(...) ((void)0)
#define lkT60_noteEndState(...) ((void)0)
#define lkT60_applyEndState(...) ((void)0)
#define dComIfGp_event_runCheck() event
#define LinkActionCheckPlayerGuard(...) guarded
#define LK_checkCurse() cursed
#define lk_abs(x) std::abs(int(x))
#define dComIfGp_getDoStatus() 0
#define lk_anmSetFrame(a,...) ((void)(a))
#define cLib_addCalcAngleS(...) ((void)0)
// Legacy projections are adversarial. No live recovery may use either.
// A genuine one-step frame uses the unprojected controller and J3D checkPass.
// Keep the adversarial projections for the existing bypass controls.
#define lkT60_endRate(fc) (t60::steps()==1 ? (fc)->getRate() : 0.f)
#define lkT60_cutEndFrame(fc) (t60::steps()==1 ? (fc)->getFrame() : 100.f)
#define lkT60_pass(fc,f) (t60::steps()==1 ? static_cast<Playback*>(fc)->checkPass(f) : (fc)->getFrame() == (f))
BOOL daPy_lk_c::checkEquipAnime() { return equip; }
BOOL daPy_lk_c::procCutTurnCharge_init() { ++charges; return commonProcInit(0x58); }
BOOL daPy_lk_c::procCutTurn_init(BOOL) { ++spins; return commonProcInit(0x55); }
BOOL daPy_lk_c::commonProcInit(int proc) {
    lkT60_procEntered(gabi::ea(&mCurProc));
    mCurProc = proc;
    m34C5 = 0;
    mNoResetFlg0 = mNoResetFlg0 & ~4u;
    return true;
}
int daPy_lk_c::changeCutProc() {
    ++starts;
    mCutComboCount = mCutComboCount + 1;
    return procCutF_init(0);
}
BOOL daPy_lk_c::setSingleMoveAnime(int, float rate, float start, int end, float) {
    for (auto* fc : {&mFrameCtrlUnder[0],&mFrameCtrlUpper[0]}) {
        fc->mFrame = start;
        fc->mRate = rate;
        fc->mStart = start;
        fc->mEnd = end;
        lkT60_markAnmSet(gabi::ea(fc));
    }
    return true;
}
#define LK_checkNormalSwordEquip() true
#define LK_swordAnim_changeBckOnly(...) ((void)0)
#define lk_anm_setFrame_hd(a,...) ((void)(a))
#define LK_cXyzZero_copy(...) ((void)0)
#define LK_voiceStart(...) ((void)0)
#define lk_onPlayerStatus0(...) ((void)0)
void daPy_lk_c::setNormalCutAtParam(u8) {}
u32 daPy_lk_c::seStartSwordCut(u32) { ++sounds; return 0; }
void Link08_setSpecialBattle(daPy_lk_c*,s32) {}
void Link08_setShapeAngleToAtnActor(daPy_lk_c*) {}
BOOL Link08_changeSpecialBattle(daPy_lk_c*) { std::abort(); }
BOOL Link08_changeCutReverseProc(daPy_lk_c* a,u32) { return reverse && a->commonProcInit(0x5a); }
BOOL Link08_checkNextMode(daPy_lk_c* a,s32 noStick) {
    ++checks;
    if (a->checkNextActionFromButton()) return true;
    if (noStick) return false;
    ++forced;
    return a->commonProcInit(4);
}
struct PauseTimers { be<s8> pauseTimer, nextPauseTimer; };
static auto& l_timers = *gabi::at<PauseTimers>(kT60PauseTimer);
static s8 dScnPly_cLib_calcTimer_s8(u32 addr) {
    auto& timer = *gabi::at<be<s8>>(addr);
    if (timer) timer = timer - 1;
    return timer;
}
void LinkMotionApi::addVector(cXyz* a,cXyz* b,cXyz* out) {
    out->z = a->z + b->z; // straight ahead on level ground
}
#define PORT_LINK_MOVE(v) (v)
// The held-input branch also dispatches swimming. No cut case may enter it.
#define dComIfGp_getShipActor() (std::abort(), static_cast<fopAc_ac_c*>(nullptr))
extern "C" hybridLink::Swim* hybridLink::wwhd_fork_swim() { std::abort(); }
BOOL daPy_lk_c::checkNextModeSwim() { std::abort(); }
void daPy_lk_c::setSpeedAndAngleSwim() { std::abort(); }
#include "cut.inc"
#undef dComIfGp_getShipActor

static void dispatch() {
    ++bodies;
    switch (p->mCurProc) {
        case 0x41: p->procCutA(); break;
        case 0x42: p->procCutF(); break;
        case 0x43: p->procCutR(); break;
        case 0x44: p->procCutL(); break;
        case 0x47: p->procCutExA(); break;
        case 0x4a: p->procCutKesa(); break;
        default: p->checkNextActionFromButton();
    }
}

// Native animation tables in player_main_02, windows in player_main_08.
// Rate in tenths of a frame per original tick.
struct Cut { int proc, rate, end, on, off, recovery, buffer, timer; float kick, decay; };
constexpr Cut cuts[] = {
    {0x41,12,19,5,11,16,1,2,10,2.6f}, {0x42,12,19,5,12,17,2,2,8,.95f},
    {0x43,12,19,6,12,16,3,2,1,.95f}, {0x44,12,18,5,10,16,4,2,1,.95f},
    {0x47,11,21,12,18,18,26,1,0,4}, {0x4a,13,49,22,26,32,31,2,0,4}
};
static void step(int phase) {
    ++wwhd_t60_step_counter;
    wwhd_t60_stepk = (phase & 1)+1;
    wwhd_t60_steps = 2;
    wwhd_t60_tick30 = phase & 1;
    wwhd_t60_first = !wwhd_t60_tick30;
    wwhd_t60_dt = .5f;
    if (t60::first_step()) gabi::store<u32>(0x101ff558,t60_step_counter());
}
static void begin(int phase, Cut cut) {
    static u32 id;
    step(phase);
    std::memset(static_cast<void*>(p),0,sizeof(*p));
    p->mBsPcId = ++id;
    p->mCurProcFunc.i = -1;
    p->mEquipItem = 0x103;
    p->mCutComboCount = 1;
    p->mCutComboTimer = cut.timer;
    p->mNoResetFlg0 = 4;
    buttonMode = 2;
    guarded = cursed = equip = event = reverse = false;
    starts = charges = sounds = checks = bodies = forced = spins = 0;
    lkT60_procOpen(gabi::ea(&p->mCurProc));
    p->commonProcInit(cut.proc);
    p->setSingleMoveAnime(0,cut.rate/10.f,4,cut.end,0);
}
static void play(bool edge, bool hold) {
    edgeB = edge;
    holdB = hold;
    p->setStickData();
    p->mResetFlg0 = 0;
    p->animeUpdate();
    p->execute();
    p->mNoResetFlg0 = (p->mNoResetFlg0 & ~0x40u) | ((p->mResetFlg0 & 2) ? 0x40 : 0);
}

static float maxFrameError;
static double maxTravelError;
static void trace(int phase, Cut cut, int press, float entry=0) {
    begin(phase,cut);
    p->mNormalSpeed = entry;
    p->speedF = entry;
    float speed = entry;
    double distance = 0;
    float z = 0;
    bool sounded = false;
    // Integer twentieths avoid using the production float comparison as
    // the oracle. The original stop is >= end, run-out strictly > recovery.
    for (int i=1; i<=80; ++i) {
        step(phase+i);
        const int frame = 80 + cut.rate*i;
        const bool stop = frame >= 20*cut.end;
        const bool open = frame > 20*cut.recovery || stop;
        const bool follow = press && press<=i && open;
        if (fault=="early" && !open && frame+cut.rate > 20*cut.recovery)
            p->mFrameCtrlUnder[0].mFrame = p->mFrameCtrlUnder[0].getFrame() + cut.rate/20.f;
        play(i==press,i==press);
        CHECK((checks>0)==open,"early");
        CHECK(starts==int(follow) && !charges && !spins,"combo");
        CHECK(forced==int(stop && !follow),"stop");
        if (follow || stop) {
            CHECK(!p->m34C5 && p->mNormalSpeed==0,"exit");
            CHECK(t60::first_step() || hybridLink::remainder.active(p),"exit move");
            return;
        }
        CHECK(p->m34C5==(press && i>=press ? cut.buffer : 0),"buffer");
        CHECK(bodies==i,"play");
        CHECK(p->mFrameCtrlUnder[0].mFrame == p->mFrameCtrlUpper[0].getFrame(),"upper");
        const float err = std::fabs(p->mFrameCtrlUnder[0].getFrame()-frame/20.f);
        maxFrameError = std::max(maxFrameError,err);
        // Largest observed error over both phases was 4 ulps at 32.
        CHECK(err <= 0x1p-16f,"precision");
        const bool at = frame>=20*cut.on && frame<20*cut.off;
        if (fault=="window" && at) p->mResetFlg0 = 0;
        CHECK(bool(p->mResetFlg0 & 2)==at,"window");
        CHECK(bool(p->mResetFlg0 & 1)==(at && !sounded),"start flag");
        sounded |= at;
        CHECK(sounds==int(sounded),"sound");
        if (i&1) {
            if (i==1 && cut.kick) speed = cut.kick + entry*.2f;
            speed = std::max(0.f,speed-std::clamp(speed*.7f,.5f,cut.decay));
        }
        if (fault=="double" && i==2) p->mNormalSpeed = 0;
        CHECK(float(p->mNormalSpeed)==speed,"double");
        p->speedF = speed;
        distance += speed*.5;
        float base[3]{0,0,z}, out[3];
        double whole[3]{0,0,speed}, move[3]{0,0,speed*.5};
        if (!hybridLink::remainder.add(p,base,move,out)) lkT60_posAdd(base,move,whole,out);
        z = out[2];
        maxTravelError = std::max(maxTravelError,std::abs(distance-z));
        // Peak accumulated rounding was 3.309e-6, below one ulp at 32.
        CHECK(std::abs(distance-z)<=0x1p-18,"lunge");
    }
    CHECK(false,"no exit");
}

static void heldEntry() {
    for (int proc : {4,5,6,7,8,9,0x17,0x18,0x5a,0x68}) {
        for (int block=0; block<11; ++block) {
            begin(0,cuts[0]);
            p->commonProcInit(proc);
            step(1);
            guarded = block==1;
            cursed = block==2;
            equip = block==3;
            event = block==4;
            if (block==5) p->mDemo.mDemoType = 1;
            if (block==6) mode = 0;
            if (block==7) mode = 2;
            if (block==8) p->mEquipItem = 0x33;
            if (block==10) buttonMode = 0;
            play(block!=9 && fault!="lost",true);
            CHECK(starts==int(proc<=0x18 && !block),"lost");
            CHECK(!bodies && !charges,"held");
            mode = 1;
        }
    }
}

static void expiry(int phase,Cut cut) {
    for (int press=1; press<=2*(cut.timer+1); ++press) {
        begin(phase,cut);
        step(phase+1);
        p->mFrameCtrlUnder[0].mFrame = cut.end-.25f;
        play(false,false);
        CHECK(forced==1 && p->mCurProc==4,"stop");
        for (int i=1; i<=press; ++i) {
            if (i==2) { ++wwhd_t60_step_counter; ++wwhd_fork_hit_stop_steps; }
            step(phase+1+i);
            if (fault=="expiry") p->mCutComboTimer = 0;
            play(i==press,i==press);
            CHECK(p->mCutComboTimer==(i==press ? 2 : std::max(0,cut.timer-i/2)),"expiry");
            CHECK(p->mCutComboCount==int(i<2*(cut.timer+1))+int(i==press),"expiry");
        }
        CHECK(starts==1,"expiry");
    }
}

static void chain(int phase) {
    begin(phase,cuts[1]);
    for (int i=1; i<=66; ++i) {
        step(phase+i);
        const bool press = i==1 || i==43;
        play(press,press);
        // Thrust reaches 16.6 on half 21, then crosses 17 on half 22.
        CHECK(starts==std::min(i/22,2) && !charges,"chain");
        CHECK(sounds==(i>=2)+(i>=24)+(i>=46),"repeat sound");
        if (i==22 || i==44) CHECK(p->mFrameCtrlUnder[0].getFrame()==4 && !p->m34C5,"restart");
    }
}

static void cancel(int phase) {
    begin(phase,cuts[0]);
    step(phase+1);
    play(true,true);
    CHECK(p->m34C5==1,"queued");
    step(phase+2);
    reverse=true;
    play(false,false);
    CHECK(p->mCurProc==0x5a && !p->m34C5 && !starts,"reverse");
    p->commonProcInit(4);
    step(phase+3);
    play(false,false);
    CHECK(!starts,"stale");
    begin(phase,cuts[0]);
    p->m34C5=5;
    step(phase+1);
    play(true,true);
    CHECK(p->m34C5==5,"reserved");
    for (int spin=0; spin<2; ++spin) {
        begin(phase,cuts[0]);
        step(phase+1);
        p->mFrameCtrlUnder[0].mFrame = 16;
        p->mStickSpinAngle = spin ? 0x10000 : 0;
        play(spin,true);
        CHECK(!starts && spins==spin && charges==1-spin,"hold/spin");
    }
}

static void boundary(int phase) {
    // A real sub-10 frame without a matching sequence must stay active.
    begin(phase,cuts[3]);
    step(phase+1);
    auto& fc = p->mFrameCtrlUnder[0];
    fc.mFrame = std::nextafter(10.f,0.f);
    p->procCutL();
    CHECK(p->mResetFlg0 & 2,"near miss");
    p->mResetFlg0 = 0;
    fc.mFrame = 10;
    p->procCutL();
    CHECK(!(p->mResetFlg0 & 2),"exclusive end");
    fc.mFrame = 16;
    p->mItemTrigger = p->mItemButton = 2;
    p->procCutL();
    CHECK(!checks && p->m34C5==4,"strict");
    step(phase+2);
    p->mItemTrigger = p->mItemButton = 0;
    fc.mFrame = std::nextafter(16.f,17.f);
    p->procCutL();
    CHECK(checks==1 && starts==1,"strict");
    for (int bypass=0; bypass<4; ++bypass) {
        begin(phase,cuts[3]);
        if (bypass==0) mode=0;
        if (bypass==1) mode=2;
        if (bypass==2) wwhd_t60_dt=1;
        if (bypass==3) p->mDemo.mDemoType=1;
        p->procCutL();
        CHECK(forced==1,"legacy projection");
        mode=1;
    }
}

static void thrustThaw(int entry, int request, int duration, bool live) {
    begin(entry,cuts[1]);
    p->procCutF_init(0);
    const unsigned start = fork60::hit_clock::stamp();
    int elapsed = 0, physical = 0, frozen = 0, full = 0;
    bool world = true;
    double distance = 0;
    float speed = 0;
    // Count gameplay in half ticks from init. A pause request in either
    // half leaves the contact frame intact. Also inject loss of the scene
    // reservation to retain coverage for a single full-step handoff.
    SceneState scene{live ? dScnPly::MODE_GAME : 0};
    for (int frame=0; frame<9+duration; ++frame) {
        const int n = world ? 2 : 1;
        for (int k=frame ? 1 : entry+1; k<=n; ++k) {
            ++physical;
            wwhd_t60_steps=n;
            wwhd_t60_stepk=k;
            wwhd_t60_first=k==1;
            wwhd_t60_tick30=k==n;
            wwhd_t60_dt=1;
            if (t60_frame_work_step()) {
                gabi::store<u32>(0x101ff558,t60_step_counter());
                wwhd_t60_world60=0;
                reserveSteps(&scene);
                hybridCheck("scene-clock",wwhd_t60_world60==int(live),"live=%d",live);
                world = calcPauseTimer()==0 || wwhd_t60_world60;
            }
            t60_set_dt(t60_step_dt());
            const bool paused = t60_frame_isPause([] { return int(l_timers.pauseTimer); });
            const bool stop = frame>=3 && frame<3+duration;
            hybridCheck("thrust-thaw",paused==stop && n==(!live && frame>=4 && frame<=3+duration ? 1 : 2),
                        "entry=%d request=%d stop=%d frame=%d k=%d paused=%d steps=%d",
                        entry,request,duration,frame,k,paused,n);
            if (paused) ++frozen;
            else if (frame || k!=entry+1) {
                full += n==1;
                play(false,false);
                p->posMoveFromFootPos();
            }
            if (!stop && (frame || k!=entry+1)) {
                // Original forward kick at 5.2 (lookahead crosses 6), then
                // one capped decay BEFORE each full tick of travel. A full
                // play straddling an impulse owes one share of each speed.
                for (int i=0; i<(!live && duration && frame==3+duration ? 2 : 1); ++i) {
                    if (!elapsed) speed=8;
                    if (!(elapsed++ & 1))
                        speed=std::max(0.f,speed-std::clamp(speed*.7f,.5f,.95f));
                    distance+=speed*.5;
                }
            }
            const float z=p->current.pos.z;
            // Same float impulses, exact half shares. Existing uninterrupted
            // traces measured up to 3.309e-6 accumulation error (one ulp at 32).
            hybridCheck("thrust-thaw",p->mNormalSpeed==speed && std::abs(z-distance)<=0x1p-18 &&
                        std::abs(p->mFrameCtrlUnder[0].getFrame()-(80+elapsed*12)/20.f)<=0x1p-16f &&
                        p->mCurProc==0x42 && sounds==int(elapsed>=2),
                        "entry=%d request=%d stop=%d dt=%g half=%d speed=%g/%g z=%.9g/%.9g anim=%g sounds=%d",
                        entry,request,duration,t60::dt(),elapsed,float(p->mNormalSpeed),speed,z,distance,
                        p->mFrameCtrlUnder[0].getFrame(),sounds);
            if (frame==2 && k==request && duration) {
                hybridCheck("thrust-thaw",(p->mResetFlg0&2)!=0,"inactive thrust at pause request");
                l_timers.nextPauseTimer=duration;
                t60_next_pause_mark_set();
            }
            finishPhysicalStep();
        }
    }
    hybridCheck("thrust-thaw",full==int(!live && duration!=0) && frozen==(live ? duration*2 : duration ? duration+1 : 0) &&
                fork60::hit_clock::stamp()-start==unsigned(physical-frozen) && bodies==physical-frozen-1,
                "entry=%d request=%d stop=%d full=%d frozen=%d bodies=%d",entry,request,duration,full,frozen,bodies);
}

int main(int argc,char** argv) {
    if (argc>1) fault=argv[1];
    CHECK(VirtualAlloc(p,0x200000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)==p,"guest");
    heldEntry();
    for (int phase : {0,1}) {
        for (Cut cut : cuts) {
            const int first = 20*(cut.recovery-4)/cut.rate+1;
            for (int press : {0,1,first-1,first,first+1}) trace(phase,cut,press);
            trace(phase,cut,1,5);
            expiry(phase,cut);
        }
        cancel(phase);
        chain(phase);
        boundary(phase);
    }
    mode=1;
    l_timers.pauseTimer=0;
    for (int k : {1,2}) {
        wwhd_t60_steps=2;
        wwhd_t60_stepk=k;
        wwhd_t60_tick30=k==2;
        const auto start=fork60::hit_clock::stamp();
        for (int gate : {1,2,3,0}) {
            menu=gate&1;
            overlay=gate&2;
            // Multiple paused actors still freeze just one step.
            renewals=0;
            for(unsigned a=1;a<=4;++a) require(actorPause(a)==bool(gate),"actor pause",__LINE__);
            require(renewals==unsigned(gate && k==2),"frozen rider",__LINE__);
            finishPhysicalStep();
            require(fork60::hit_clock::stamp()==start+unsigned(!gate),"clock",__LINE__);
        }
    }
    std::printf("Hybrid cut input. Max frame error %.9g, travel error %.9g\n",
                maxFrameError,maxTravelError);
    for (int entry : {0,1}) for (int request : {1,2}) for (int duration : {0,1,4})
        for (bool live : {false,true}) thrustThaw(entry,request,duration,live);
    return hybridResults();
}
