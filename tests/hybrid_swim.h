// Surface stroke with fixed animation phase, no waves, fatigue, talk or wall.
struct PauseTimers { be<s8> pauseTimer, nextPauseTimer; };
static auto& l_timers = *gabi::at<PauseTimers>(kT60PauseTimer);
static s8 dScnPly_cLib_calcTimer_s8(u32 addr) {
    auto& timer = *gabi::at<be<s8>>(addr);
    if (timer) timer = timer - 1;
    return timer;
}
s8 calcPauseTimer();
static int boards;
static auto* shipActor = gabi::at<fopAc_ac_c>(0x1000a000);
#define dComIfGp_getShipActor() shipActor
#include "boarding.inc"
static Ship60NextMode pending;
static auto& nextMode = reinterpret_cast<player02tail::ShipView*>(shipActor)->mNextMode;
static int ready;
static void shipStep() {
    // The idle ship executes before Link. Model procWait's sole ready
    // transition around the real reader, closing write and saved request.
    ship60_nextModeEnter(pending,shipActor,&nextMode);
    if (!ready && nextMode==3) ++ready;
    nextMode=ready ? 3 : 0;
    ship60_nextModeLeave(pending,shipActor,&nextMode);
}
#define LK_checkAttentionLock() locked
#define dComIfGp_checkPlayerStatus0_l(...) false
#define dComIfGp_setDoStatus_l(x) (prompt=(x))
#define dComIfGp_setPlayerStatus0(...) ((void)0)
#define Link07_orderTalkEvent(...) false
#define setTalkStatus() false
#define Link07_getTalkPartner(...) nullptr
#define cLib_targetAngleY(...) 0
#define lkT60_endFrame(fc) ((float)(fc)->mFrame)
#define lkT60_pass(...) false
#define lk07_perFrame() t60::tick30()
#define cM_rndF(...) .15f
#define getSwimTimerRate() 0.f
#define changeSwimOutProc() false
#define changeSwimUpProc() false
#define setSwimTimerStartStop() ((void)0)
#define setSwimTail() ((void)0)
#define setSwimMoveAnime(anm) ((void)(anm))
#define setTextureAnime(...) std::abort()
#define swimOutAfter(...) std::abort()
#define seStartOnlyReverb(...) ((void)0)
#define deleteEquipItem(...) std::abort()

static void beginSwim(int action,float speed) {
    start(speed);
    p->mCurProc = action;
    p->mCurProcFunc.i = -1;
    p->mModeFlg = 0x40000;
    p->mNoResetFlg0 = 0x180;
    p->mAcch.m_flags = dBgS_Acch::WATER_IN;
    p->mEquipItem = 0x100;
    p->mFrameCtrlUnder[0].mEnd = 40;
    LinkAction(p).mAnmRatioUnder[0].mpAnmFrame = gabi::at<be<float>>(0x1000b000);
    locked = eventRunning = false;
    buttonMode = 1;
    boards = ready = 0;
    pending = {};
    nextMode=0;
    shipActor->attention_info.flags = fopAc_Attn_ACTION_SHIP_e;
    p->mpAttnActorA = shipActor;
}
static void swimHalf(int phase, float stick, s16 target, bool press=false) {
    tick(phase);
    if (t60_frame_work_step()) assert(calcPauseTimer()==0);
    assert(!t60_frame_isPause([] {return int(l_timers.pauseTimer);}));
    shipStep();
    p->mOldStickDistance = p->mStickDistance;
    p->mOldStickAngle = p->mStickAngle;
    p->mStickDistance = stick;
    p->mStickAngle = p->mMoveTargetAngleY = target;
    prompt=0;
    holdA=edgeA=press;
    p->execute();
    p->posMoveFromFootPos();
    if (!phase) lkT60Bg::midpoint.checked(p,lkT60_frameTag(),p->mAcch.m_flags,0,false);
}
// A request in either half freezes the following pairs. The scene
// timer runs on the opening, and neither paused half dispatches Link.
static void freezeSwim(int duration) {
    const auto start=fork60::hit_clock::stamp();
    for (int n=0;n<duration*2;++n) {
        tick(n%2);
        if (t60_frame_work_step()) calcPauseTimer();
        const bool stopped=t60_frame_isPause([] {return int(l_timers.pauseTimer);});
        assert(stopped);
        fork60::hit_clock::finishStep(stopped);
    }
    assert(fork60::hit_clock::stamp()==start);
}
static void stoppedSwim() {
    for (int request : {0,1}) for (int duration : {0,1,4}) {
        beginSwim(0x37,12);
        for (int k : {0,1}) {
            swimHalf(k,1,k ? -32768 : 0);
            if (k==request && duration) {
                l_timers.nextPauseTimer=duration;
                t60_next_pause_mark_set();
            }
            assert(!t60_frame_isPause([] {return int(l_timers.pauseTimer);}));
        }
        freezeSwim(duration);
        assert(p->current.pos.z==1.5f && p->speed.z==-12);
        // Timer expires at the next opening. Finish the late deceleration
        // before the first acceleration in the new heading.
        swimHalf(0,1,-32768);
        hybridCheck("swim-thaw",p->current.pos.z==-3.375f && p->speed.z==-10.5f,
                    "request=%d duration=%d z=%g vz=%g",request,duration,double(p->current.pos.z),double(p->speed.z));
        swimHalf(1,1,-32768);
        hybridCheck("swim-thaw",p->current.pos.z==-9.75f && p->speed.z==-12,
                    "request=%d duration=%d recovery z=%g vz=%g",request,duration,double(p->current.pos.z),double(p->speed.z));
    }
}
static void menuSwim() {
    // Actor pause can also come from a menu with a zero hit timer.
    // Only a genuine pause preserves the interval. A new command,
    // replaced actor or unrelated missed execution invalidates it.
    for (int test=0;test<4;++test) {
        beginSwim(0x37,12);
        swimHalf(0,1,0);
        swimHalf(1,1,-32768);
        for (int k : {0,1}) {
            tick(k);
            if (test!=3) fork60::hit_clock::noteActorPause();
            fork60::hit_clock::finishStep(false);
        }
        if (test==2) p->mBsPcId=p->mBsPcId+1;
        swimHalf(0,1,test==1?0:-32768);
        const float z=test==0 ? -3.375f : test==1 ? 6.375f : -5.625f;
        const float vz=test==0 ? -10.5f : test==1 ? 10.5f : -13.5f;
        hybridCheck("swim-thaw",p->current.pos.z==z && p->speed.z==vz,
                    "menu control=%d z=%g vz=%g",test,double(p->current.pos.z),double(p->speed.z));
    }
}
static void stoppedBoarding() {
    for (int request : {0,1}) for (int press : {0,1}) for (bool after : {false,true}) {
        beginSwim(0x36,0);
        p->mpAttnEntryA=0x10009000;
        gabi::at<Link07::AttentionEntry>(p->mpAttnEntryA)->mType=7;
        for (int k : {0,1}) {
            swimHalf(k,after ? 0 : 1,0,!after && k==press);
            if (k==request) {
                l_timers.nextPauseTimer=3;
                t60_next_pause_mark_set();
            }
        }
        freezeSwim(3);
        hybridCheck("swim-thaw",!ready && boards==int(!after),
                    "premature ship change request=%d press=%d after=%d",request,press,after);
        for (int k : {0,1}) swimHalf(k,1,0,after && k==press);
        hybridCheck("swim-thaw",boards==1 && ready==int(!after),
                    "handoff request=%d press=%d after=%d boards=%d ready=%d",request,press,after,boards,ready);
        swimHalf(0,1,0);
        hybridCheck("swim-thaw",boards==1 && ready==1 && !pending.pending,
                    "delivery request=%d press=%d after=%d",request,press,after);
    }
}
static void swimChecks() {
    stoppedBoarding();
    menuSwim();
    stoppedSwim();
    // At stroke phase zero the multiplier is one. The HD snap changes
    // heading immediately and accelerates by 3*cos(pi) = -3.
    for (int phase : {0,1}) {
        beginSwim(0x37,12);
        if (phase) swimHalf(0,1,0);
        const double v=12+1.5*phase, z=phase*(6+3*.375);
        swimHalf(phase,1,-32768);
        hybridCheck("swim-reverse",p->current.angle.y==-32768 && p->mNormalSpeed==v-1.5 &&
                    p->speed.z==-(v-1.5) && p->current.pos.z==z-v*.5+3*.375,
                    "phase=%d z=%g vz=%g normal=%g",phase,double(p->current.pos.z),
                    double(p->speed.z),double(p->mNormalSpeed));
        swimHalf(!phase,1,-32768);
        hybridCheck("swim-reverse",p->current.pos.z==z-v+3 && p->speed.z==3-v,
                    "steady snap phase=%d z=%g vz=%g",phase,double(p->current.pos.z),double(p->speed.z));
        swimHalf(phase,1,-32768);
        hybridCheck("swim-reverse",p->current.pos.z==z-v+3-(v-3)*.5-3*.375 && p->speed.z==1.5-v,
                    "recovery phase=%d z=%g vz=%g",phase,double(p->current.pos.z),double(p->speed.z));
    }
    // A brief reversal must not consume time after a second input.
    beginSwim(0x37,12);
    swimHalf(0,1,-32768);
    swimHalf(1,1,0);
    hybridCheck("swim-reverse",p->current.pos.z==-0.75f && p->speed.z==9,
                "reverse twice z=%g vz=%g",double(p->current.pos.z),double(p->speed.z));
    // At one third of a stroke the multiplier is .6+.4*abs(cos(pi/3)).
    // The rounded frame fraction and pi contribute < 2e-7 radians,
    // plus up to four float roundings at magnitudes below 16.
    beginSwim(0x37,12);
    p->mFrameCtrlUnder[0].mEnd=30;
    p->mFrameCtrlUnder[0].mFrame=10;
    for (int k : {0,1}) {
        swimHalf(k,1,0);
        const double t=(k+1)*.5;
        constexpr double error=16*.4*2e-7+4*0x1p-20;
        hybridCheck("swim-reverse",std::abs(p->current.pos.z-.8*(12*t+3*t*(t+1)/2))<=error &&
                    std::abs(p->speed.z-.8*(12+3*t))<=error,
                    "stroke phase=%d z=%g vz=%g",k,double(p->current.pos.z),double(p->speed.z));
    }
    // Legacy keeps the first chase and its closing full chord.
    mode=0;
    beginSwim(0x37,12);
    swimHalf(0,1,0);
    swimHalf(1,1,-32768);
    assert(p->current.pos.z==-15 && p->speed.z==-15);
    mode=1;
    // An ordinary turn across signed wrap eases by 1200 units.
    // The original chord uses that full heading at a shared endpoint.
    beginSwim(0x37,9);
    p->current.angle.y=p->shape_angle.y=32000;
    for (int k : {0,1}) {
        swimHalf(k,1,(s16)36000);
        const double t=(k+1)*.5, dv=3*std::cos(unit*1200);
        const double travel=9*t+dv*t*(t+1)/2;
        // <16: up to four single-precision roundings in the speed,
        // stroke multiplier, trigonometric product and position.
        hybridCheck("swim-reverse",p->current.angle.y==(s16)(32000+600*(k+1)) &&
                    p->shape_angle.y==p->current.angle.y &&
                    std::abs(p->current.pos.z-travel*std::cos(unit*33200))<=4*0x1p-20 &&
                    std::abs(p->current.pos.x-travel*std::sin(unit*33200))<=4*0x1p-20,
                    "turn phase=%d yaw=%d z=%g",k,int(p->current.angle.y),double(p->current.pos.z));
    }
    beginSwim(0x36,0);
    swimHalf(0,1,0);
    swimHalf(1,1,-32768);
    hybridCheck("swim-reverse",p->current.pos.z==1.5f && p->speed.z==0,
                "entry reversal z=%g vz=%g",double(p->current.pos.z),double(p->speed.z));
    for (bool moving : {false,true}) for (int phase : {0,1})
        for (int test=0;test<(phase?9:5);++test) {
            beginSwim(moving?0x37:0x36,moving?12:0);
            p->mpAttnEntryA=0x10009000;
            auto* entry=gabi::at<Link07::AttentionEntry>(p->mpAttnEntryA);
            entry->mType=7;
            const float stick=moving?0:1;
            swimHalf(0,stick,0);
            assert(p->mCurProc==(moving?0x36:0x37) && !boards);
            if (!phase) swimHalf(1,stick,0);
            if (test==1) p->mpAttnEntryA=0;
            if (test==2) entry->mType=4;
            if (test==3) buttonMode=0;
            if (test==5) shipActor->attention_info.flags=0;
            if (test==6) p->mpAttnActorA=nullptr;
            if (test==7) eventRunning=true;
            if (test==8) p->mDemo.mDemoType=1;
            swimHalf(phase,stick,0,test!=4);
            const int expected=test==0;
            hybridCheck("swim-board",boards==expected && (p->mCurProc==0x86)==bool(expected),
                        "phase=%d moving=%d test=%d boards=%d",phase,moving,test,boards);
            p->mpAttnEntryA=0x10009000;
            entry->mType=7;
            buttonMode=1;
            shipActor->attention_info.flags=fopAc_Attn_ACTION_SHIP_e;
            p->mpAttnActorA=shipActor;
            p->mDemo.mDemoType=0;
            eventRunning=false;
            swimHalf(!phase,stick,0);
            hybridCheck("swim-board",boards==expected,"replay phase=%d boards=%d",phase,boards);
            if (!expected) {
                swimHalf(phase,stick,0,true);
                hybridCheck("swim-board",boards==1 && p->mCurProc==0x86,
                            "fresh press after cancellation phase=%d test=%d boards=%d",phase,test,boards);
            }
        }
}
