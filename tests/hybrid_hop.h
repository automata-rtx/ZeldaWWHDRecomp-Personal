// Isolated lock-on procedures in the same unit as posMoveFromFootPos.
// Supply pad samples, a fixed target straight ahead, no competing items,
// and animation/audio services. The game owns procedure entry and holds.
using player04b::DIR_LEFT;
using player04b::DIR_RIGHT;
using player04b::DIR_FORWARD;
using player04b::DIR_BACKWARD;
static bool edgeA, holdA, sampledA, eventRunning, locked;
static u8 buttonMode, prompt;
static int voices, poses, rolls, flips, otherVoices, landings;
static void hopVoice(int voice) {
    voices += voice == 5;
    otherVoices += voice == 7;
}
BOOL daPy_lk_c::setSingleMoveAnime(int anim,float,float,int,float) {
    poses += anim == 0x10 || anim == 0x11;
    rolls += anim == 0x32;
    flips += anim == 0x3d;
    return true;
}
void daPy_lk_c::setFrontWallType() {}
BOOL daPy_lk_c::changeFrontWallTypeProc() { return false; }
void daPy_lk_c::setSpeedAndAngleAtnBack() { std::abort(); }
void daPy_lk_c::setSpeedAndAngleNormal(s16) { std::abort(); }
void daPy_lk_c::setShapeAngleToAtnActor() { shape_angle.y = 0; }
void daPy_lk_c::setBlendMoveAnime(float) {}
void daPy_lk_c::setBlendAtnMoveAnime(float) {}
int daPy_lk_c::orderTalk() { return 0; }
int daPy_lk_c::changeSlideProc() { return 0; }
BOOL daPy_lk_c::checkIceSlipFall() { return false; }
BOOL daPy_lk_c::checkJumpFlower() { return false; }
BOOL daPy_lk_c::checkAtnWaitAnime() { return true; }
BOOL daPy_lk_c::checkUpperReadyThrowAnime() { return false; }
BOOL daPy_lk_c::checkBoomerangAnime() { return false; }
BOOL daPy_lk_c::checkBowAnime() { return false; }
BOOL daPy_lk_c::checkRopeAnime() { return false; }
BOOL daPy_lk_c::changeWaitProc() { return false; }
BOOL daPy_lk_c::procAtnActorWait_init() { return false; }
void daPy_lk_c::checkNextActionItemFly() {}
BOOL daPy_lk_c::checkJumpCutFromButton() { return false; }
BOOL daPy_lk_c::checkFanGlideProc(int) { return false; }
BOOL daPy_lk_c::procSideStepLand_init() { ++landings; return true; }
namespace player02tail {
static void supplyPrompt(u8 status) { if (!prompt) prompt = status; }
static void unusedAStatus(u8) {}
}
namespace player02 { static bool noGuard() { return false; } }
namespace gabi {
// Resolve the guest function pointer to its isolated procedure.
static void hopBody(u32 obj) {
    assert(obj == ea(p));
    switch (int(p->mCurProc)) {
    case 4: p->procWait(); break;
    case 7: p->procAtnMove(); break;
    case 8: p->procAtnActorWait(); break;
    case 9: p->procAtnActorMove(); break;
    case 10: p->procSideStep(); break;
    case 0x36: p->procSwimWait(); break;
    case 0x37: p->procSwimMove(); break;
    default: break; // Unexpected destinations are checked at the call site.
    }
}
}
#define call_ptr(fn,obj) hopBody(((void)(fn),obj))
#define lkT60RootMode_held(...) ((void)0)
#define lkT60ShipRide_held(...) ((void)0)
#undef dComIfGp_event_runCheck
#define dComIfGp_event_runCheck() eventRunning
#define checkShipRideUseItem(...) 0
#define lk_setSelectItemHD(...) std::abort()
#define CPad_CHECK_TRIG_A(...) edgeA
#define CPad_CHECK_HOLD_A(...) holdA
#define lk_checkAttentionLock(...) locked
#define lk_walkStep(...) false
#define checkPlayerGuard(...) noGuard()
#define setDoStatusIfBlank(v) supplyPrompt(v)
#define setAStatusIfBlank(v) unusedAStatus(v)
#define dComIfGp_getDoStatus() prompt
#define PORT_QUICK_USE_AT(...) ((void)0)
#define checkNextBoomerangMode() false
#define checkNextBowMode() false
#define checkNextHookshotMode() false
#define checkNextRopeMode() false
#define procVomitJump_init(...) false
#define LinkActionVoiceStart(player,voice) hopVoice(voice)
#define fopAcM_searchActorAngleY(...) 0
#define cLib_addCalcAngleS nativeTurn
#define cLib_distanceAngleS(a,b) std::abs((int)(s16)((a)-(b)))
#define lk05ProcFall_init(...) std::abort()
#define lk05CheckItemChangeFromButton(...) ((void)0)
#include "hybrid_swim.h"
#include "hop.inc"

static void beginLock(int proc, s16 yaw, int item) {
    start(proc == 9 ? 12 : 0);
    p->mCurProc = proc;
    p->mCurProcFunc.i = -1;
    p->mEquipItem = item;
    p->mMaxNormalSpeed = 12;
    p->mpAttnActorLockOn = gabi::at<fopAc_ac_c>(0x10009000);
    LinkAction(p).m_anm_heap_upper[2].mIdx = 0xffff;
    p->current.angle.y = yaw;
    p->mMoveTargetAngleY = yaw;
    p->mStickDistance = 1;
    locked = true;
    eventRunning = false;
    buttonMode = 1;
    voices = poses = rolls = flips = otherVoices = landings = 0;
}

static void sample(int k, bool press, bool down, u8 status = 0) {
    tick(k);
    edgeA = press;
    holdA = down;
    prompt = status;
    p->mResetFlg0 = 0;
    p->execute();
    p->posMoveFromFootPos();
    // Level ground. Inspect the raw move before any floor snap.
    p->mAcch.m_flags = p->current.pos.y > 0 ? 0 : dBgS_Acch::GROUND_HIT;
}

// Use established lock-on movement so the normal body gets the edge
// in either phase. Approach at 12/tick and turn sideways at z=6.
static void launch(int phase, int side) {
    beginLock(9,0,0x100);
    p->current.pos.z = phase ? 0 : -6;
    sample(0,false,false);
    if (!phase) sample(1,false,false);
    hybridCheck("hop-launch", p->current.pos.z == 6 && p->speed.z == 12 &&
                p->current.pos.y == 0 && p->current.pos.x == 0 && !poses && !voices,
                "phase=%d side=%d approach z=%g vz=%g",phase,side,
                double(p->current.pos.z),double(p->speed.z));
    p->mMoveTargetAngleY = side*0x4000;
    const double vx = side*30*std::cos(unit*0x1838);
    const double vy = 30*std::sin(unit*0x1838);
    // One float trig rounding and one speed rounding below 32. Allow
    // another half ulp per gravity add. Bound position writes below
    // 512 (x) and 64 (y), plus rounding the vertical movement share.
    constexpr double launchError = 30*0x1p-25 + 0x1p-20;
    for (int i=1; i<=26; ++i) {
        sample((phase+i-1)&1,i==1,i==1);
        const double t = i*.5;
        const auto arc = hybridReference::semiImplicitArc(0,vy,-2.4f,-175,t);
        const double speedError = launchError + i*0x1p-20;
        const double yError = t*speedError + i*(0x1p-18 + 0x1p-20);
        const double xError = t*launchError + i*0x1p-16;
        // At t=13 the ideal path is still just above the flat floor.
        hybridCheck("hop-launch", p->mCurProc == 10 && p->mDirection == (side>0 ? 2 : 3) &&
                    poses == 1 && voices == 1 && !landings && !p->mAcch.ChkGroundHit(),
                    "phase=%d side=%d t=%g proc=%d poses=%d voices=%d landings=%d y=%g",
                    phase,side,t,int(p->mCurProc),poses,voices,landings,double(p->current.pos.y));
        // cos(3*pi/2) in the host trig service leaves < 5e-15 on z,
        // far below half a position ulp at z=6.
        hybridCheck("hop-launch", std::abs(p->current.pos.x-vx*t)<=xError &&
                    p->current.pos.z == 6 && std::abs(p->speed.x-vx)<=launchError &&
                    std::abs(double(p->speed.z))<=5e-15,
                    "phase=%d side=%d t=%g x,z=(%g,%g) expected (%g,6) vx=%g expected %g",
                    phase,side,t,double(p->current.pos.x),double(p->current.pos.z),vx*t,
                    double(p->speed.x),vx);
        hybridCheck("hop-launch", std::abs(p->current.pos.y-arc.position)<=yError &&
                    std::abs(p->speed.y-arc.velocity)<=speedError,
                    "phase=%d side=%d t=%g y,vy=(%.9g,%.9g) expected (%.9g,%.9g)",
                    phase,side,t,double(p->current.pos.y),double(p->speed.y),arc.position,arc.velocity);
    }
}

enum class Input { Tap, Hold, AlreadyDown, Disabled, OtherPrompt, Forward, Unlock, Event, Demo };

// Enter lock-on movement through checkNextMode, with and without a
// target. Tap on the held half itself or at the next opening.
static void strafe(int phase, int side, int item, Input input, bool target) {
    beginLock(target ? 8 : 4,side*0x4000,item);
    p->mDirection = side > 0 ? 2 : 3;
    if (!target) p->mpAttnActorLockOn = nullptr;
    auto* actor = p->mpAttnActorLockOn.get();
    sample(0,false,input == Input::AlreadyDown);
    hybridCheck("dodge-input", p->mCurProc == (target ? 9 : 7) &&
                !voices && !poses && p->current.pos.x*side > 0,
                "phase=%d side=%d entry proc=%d prompt=%x x=%g",
                phase,side,int(p->mCurProc),int(prompt),double(p->current.pos.x));
    if (!phase) sample(1,false,input == Input::AlreadyDown);
    const bool eligible = input == Input::Tap || input == Input::Hold;
    if (input == Input::Disabled) buttonMode = 0;
    if (input == Input::Forward) p->mMoveTargetAngleY = 0;
    if (input == Input::Unlock) {
        locked = false;
        p->mpAttnActorLockOn = nullptr;
    }
    if (input == Input::Event) eventRunning = true;
    if (input == Input::Demo) p->mDemo.mDemoType = 1;
    sample(phase,input != Input::AlreadyDown,true,input == Input::OtherPrompt ? 0x1a : 0);
    const bool edge = input != Input::AlreadyDown && input != Input::Disabled;
    // Observe the pad conversion before dispatch. A successful action may
    // clear the edge and the entry hold may be replaced by a live body.
    hybridCheck("dodge-input", sampledA == edge,
                "phase=%d input=%d sampled A=%d expected=%d",phase,int(input),sampledA,edge);
    hybridCheck("dodge-input", voices == int(eligible) && poses == int(eligible) &&
                (eligible ? p->mCurProc == 10 && p->mDirection == (side>0 ? 2 : 3) &&
                 p->speed.y > 0 && p->speed.x*side > 0 && !rolls : p->mCurProc != 10),
                "phase=%d side=%d target=%d item=%x input=%d A=%d proc=%d voices=%d poses=%d expected hops=%d",
                phase,side,target,item,int(input),sampledA,int(p->mCurProc),voices,poses,int(eligible));
    const int initialVoices = voices, initialPoses = poses;
    locked = true;
    p->mpAttnActorLockOn = actor;
    eventRunning = false;
    p->mDemo.mDemoType = 0;
    buttonMode = 1;
    p->mMoveTargetAngleY = side*0x4000;
    for (int i=1;i<=2;++i) {
        sample((phase+i)&1,false,input == Input::Hold);
        hybridCheck("dodge-input", !sampledA && voices == initialVoices && poses == initialPoses &&
                    (initialPoses ? p->mCurProc == 10 : p->mCurProc != 10),
                    "phase=%d input=%d follow-up=%d unexpected hop or repeated edge, voices=%d poses=%d",
                    phase,int(input),i,voices,poses);
    }
    // A rejected edge must neither replay on release nor suppress a fresh
    // command. Use the other phase, now in established locomotion.
    if (input == Input::Disabled || input == Input::OtherPrompt || input == Input::AlreadyDown) {
        sample(1-phase,true,true);
        hybridCheck("dodge-input", p->mCurProc == 10 && poses == 1 && voices == 1 &&
                    p->speed.y > 0 && p->speed.x*side > 0,
                    "fresh A phase=%d after input=%d proc=%d voices=%d poses=%d",
                    1-phase,int(input),int(p->mCurProc),voices,poses);
    }
}

// The other two ground A destinations also replace the previous velocity.
// Strafe at 5/tick, then press forward or back at x=2.5 on either half.
// Check the first move directly, before any roll or backflip body can run.
static void turnFromStrafe(int phase, bool back) {
    beginLock(8,0x4000,0x100);
    p->mDirection = 2;
    p->current.pos.x = phase ? 0 : -2.5f;
    sample(0,false,false);
    if (!phase) sample(1,false,false);
    hybridCheck("hop-launch", p->mCurProc == 9 && p->current.pos.x == 2.5f &&
                p->speed.x == 5 && p->speedF == 5 && p->current.pos.y == 0 &&
                std::abs(double(p->current.pos.z)) < 1e-15 && !rolls && !flips && !otherVoices,
                "phase=%d back=%d strafe x=%g speed=%g",phase,back,double(p->current.pos.x),double(p->speedF));
    p->mMoveTargetAngleY = back ? -0x8000 : 0;
    sample(phase,true,true);
    hybridCheck("dodge-input", p->mCurProc == (back ? 0x22 : 0x1e) && flips == int(back) &&
                rolls == int(!back) && otherVoices == 1 && !poses && !voices,
                "phase=%d back=%d proc=%d flips=%d rolls=%d voices=%d",
                phase,back,int(p->mCurProc),flips,rolls,otherVoices);
    // The roll caps at 26.01 (20 + 1.53*5 exceeds it). The flip uses
    // v=19, g=-3. Halving these float speeds is exact and the cross-axis
    // trig residuals are below half an ulp at either destination.
    const float vz = back ? -22.5f : 26.01f;
    hybridCheck("hop-launch", p->current.pos.x == 2.5f && p->current.pos.z == vz*.5f &&
                p->speed.z == vz && (!back || (p->current.pos.y == 8.375f && p->speed.y == 17.5f)),
                "phase=%d back=%d xyz=(%g,%g,%g) vy=%g vz=%g expected x=2.5 z=%g",
                phase,back,double(p->current.pos.x),double(p->current.pos.y),double(p->current.pos.z),
                double(p->speed.y),double(p->speed.z),vz*.5);
}

static void hopChecks() {
    for (int phase : {0,1}) {
        turnFromStrafe(phase,true);
        turnFromStrafe(phase,false);
    }
    for (int phase : {0,1}) for (int side : {1,-1}) {
        launch(phase,side);
        for (bool target : {true,false}) for (int item : {0x100,0x103}) {
            for (Input input : {Input::Tap,Input::Hold,Input::AlreadyDown,Input::Disabled,Input::OtherPrompt})
                strafe(phase,side,item,input,target);
            // Only the held entry has a separate event/demo gate.
            if (phase) {
                strafe(phase,side,item,Input::Event,target);
                strafe(phase,side,item,Input::Demo,target);
            }
            if (item == 0x100) {
                strafe(phase,side,item,Input::Forward,target);
                strafe(phase,side,item,Input::Unlock,target);
            }
        }
    }
}
