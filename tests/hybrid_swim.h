// Surface stroke with fixed animation phase, no waves, fatigue, talk or wall.
struct PauseTimers { be<s8> pauseTimer, nextPauseTimer; };
static auto& l_timers = *gabi::at<PauseTimers>(kT60PauseTimer);
static s8 dScnPly_cLib_calcTimer_s8(u32 addr) {
    auto& timer = *gabi::at<be<s8>>(addr);
    if (timer) timer = timer - 1;
    return timer;
}
s8 calcPauseTimer();
static int boards, strokeStarts, bobDraws, timerUpdates;
static int exits;
static struct { struct { int mAirMeter, mItemSwimTimerStatus; } play; } swimGame;
BOOL LinkMotionApi::seaChkArea(f32,f32) { return false; }
f64 LinkMotionApi::seaCalcWave(f32,f32) { std::abort(); }
#define lk_paStatus(on) (LinkMotionGlobals::particleStatus()=(on))
#define mAcchGndPoly gabi::ea(static_cast<cBgS_PolyInfo*>(&mAcch.m_gnd))
#define dBgS_ChkPolySafe_l(poly) LinkMotionApi::chkPolySafe(nullptr,poly)
#define Player01_gameAt(addr) ((void)(addr),&swimGame)
#define Player01_resetPriTextureAnime(...) (++exits)
#define startRestartRoom(...) (std::abort(),false)
#define LK_voiceStart(...) std::abort()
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
#define cM_rndF(...) (++bobDraws,.15f)
#define getSwimTimerRate() 0.f
#define changeSwimUpProc() false
#define setSwimTimerStartStop() (++timerUpdates)
#define setSwimTail() ((void)0)
#define setSwimMoveAnime(anm) ((void)(anm),++strokeStarts)
#define setTextureAnime(...) std::abort()
#define seStartOnlyReverb(...) ((void)0)
#define deleteEquipItem(...) std::abort()

static void beginSwim(int action,float speed) {
    start(speed);
    p->mCurProc = action;
    p->mCurProcFunc.i = -1;
    p->mModeFlg = 0x40000;
    p->mNoResetFlg0 = 0x180;
    p->mAcch.m_flags = dBgS_Acch::WATER_IN;
    p->mAcch.m_ground_h=-1e9f;
    swimGame.play={100,1};
    exits=0;
    p->mEquipItem = 0x100;
    p->mFrameCtrlUnder[0].mEnd = 40;
    LinkAction(p).mAnmRatioUnder[0].mpAnmFrame = gabi::at<be<float>>(0x1000b000);
    locked = eventRunning = false;
    buttonMode = 1;
    boards = ready = 0;
    strokeStarts = bobDraws = timerUpdates = 0;
    pending = {};
    nextMode=0;
    shipActor->attention_info.flags = fopAc_Attn_ACTION_SHIP_e;
    p->mpAttnActorA = shipActor;
}
enum class River { Unchanged, Dry, Drop, Shallow, Boundary, Steep };
static void swimHalf(int phase, float stick, s16 target, bool press=false, River water=River::Unchanged) {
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
    const auto before=(u32)p->mAcch.m_flags;
    if (water!=River::Unchanged) {
        // Supply the Acch result after movement. A river can disappear
        // completely, drop away beneath Link, or become wadeable.
        const bool dry=water==River::Dry;
        p->mAcch.m_flags=dry ? 0u : dBgS_Acch::WATER_HIT;
        const float height=dry ? -1e9f : water==River::Drop ? -31.f : 0.f;
        reinterpret_cast<LinkMotionWater*>(&p->mAcch.m_wtr)->m_height=height;
        if (water!=River::Drop && !dry) {
            groundPlane=0x1000c000;
            auto* plane=player02::plane(groundPlane);
            plane->mNormal.y=water==River::Steep ? .49f : 1.f;
            plane->mNormal.x=0;
            plane->mNormal.z=std::sqrt(1.f-plane->mNormal.y*plane->mNormal.y);
            p->mAcch.m_ground_h=water==River::Boundary ? -85.f : -84.f;
            p->mAcch.m_flags=p->mAcch.m_flags|dBgS_Acch::WATER_IN;
        }
        p->setWaterY();
    }
    lkT60Bg::midpoint.checked(p,lkT60_frameTag(),before,0,false);
}
static void riverExit() {
    for (int phase : {0,1}) for (River water : {River::Dry,River::Drop,River::Shallow,River::Boundary,River::Steep}) {
        beginSwim(0x37,12);
        swimHalf(0,0,0,false,phase ? water : River::Unchanged);
        if (!phase) swimHalf(1,0,0,false,water);
        check(p->mCurProc,0x36,0,"river wait");
        check((u32)p->mNoResetFlg0 & 0x180,water==River::Dry ? 0x100 : 0x180,0,"river flags");
        const bool fall=water==River::Dry || water==River::Drop;
        const bool leave=fall || water==River::Shallow;
        const double z=p->current.pos.z;
        if (fault=="river" && phase && water==River::Dry) {
            p->mNoResetFlg0=0x180;
            p->mWaterY=0;
        }
        swimHalf(phase,1,0);
        check(p->mCurProc,fall ? 0x27 : leave ? 6 : 0x37,0,"river destination");
        check(exits,leave,0,"river exit count");
        check(strokeStarts,!leave,0,"river stroke");
        check(swimGame.play.mAirMeter,leave?0:100,0,"river air");
        check(p->current.pos.y,0,0,"river height");
        if (fall) check(p->current.pos.z,z,0,"river fall drift");
        swimHalf(!phase,1,0);
        check(exits,leave,0,"river double exit");
        check(strokeStarts,!leave,0,"river stale restart");
    }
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
static void restartSwim() {
    for (int phase : {0,1}) for (bool board : {false,true}) {
        beginSwim(0x37,12);
        swimHalf(0,0,0);
        if (!phase) swimHalf(1,0,0);
        assert(p->mCurProc==0x36 && p->mNormalSpeed==12 && !strokeStarts);
        const double z=p->current.pos.z;
        const int timers=timerUpdates, draws=bobDraws;
        if (board) {
            p->mpAttnEntryA=0x10009000;
            gabi::at<Link07::AttentionEntry>(p->mpAttnEntryA)->mType=7;
        }
        if (phase && fault=="swim-hold") hybridLink::wwhd_fork_swim()->waiting=nullptr;
        swimHalf(phase,1,0,board);
        check(p->mCurProc,board?0x86:0x37,0,"swim restart destination");
        check(boards,board,0,"boarding priority");
        check(strokeStarts,!board,0,"stroke entry");
        if (phase) {
            check(bobDraws,draws,0,"held bob");
            check(timerUpdates,timers,0,"held timer");
        }
        if (!board) {
            check(p->current.pos.z,z+7.125,0,"restart travel");
            check(p->speed.z,13.5,0,"restart velocity");
        }
        swimHalf(!phase,1,0);
        check(strokeStarts,!board,0,"repeat stroke");
        check(boards,board,0,"repeat boarding");
        if (!board) {
            check(p->current.pos.z,z+15,0,"restart endpoint");
            check(p->speed.z,15,0,"restart final speed");
        }
    }
    for (int cancel=0;cancel<8;++cancel) {
        beginSwim(0x37,12);
        swimHalf(0,0,0);
        if (cancel==0) locked=true;
        if (cancel==1) eventRunning=true;
        if (cancel==2) p->mDemo.mDemoType=1;
        if (cancel==3) p->mNoResetFlg0=0x80;
        if (cancel==4) p->mAcch.m_flags=dBgS_Acch::WATER_IN|dBgS_Acch::WALL_HIT;
        if (cancel==5) p->mBsPcId=p->mBsPcId+1;
        if (cancel==7) {
            p->mAcch.m_flags=dBgS_Acch::WATER_IN|dBgS_Acch::WALL_HIT;
            lkT60Bg::midpoint.checked(p,lkT60_frameTag(),dBgS_Acch::WATER_IN,0,false);
        }
        swimHalf(1,cancel==6?.05f:1.f,0);
        check(p->mCurProc,0x36,0,"cancelled restart");
        check(strokeStarts,0,0,"cancelled animation");
        locked=eventRunning=false;
        p->mDemo.mDemoType=0;
        p->mNoResetFlg0=0x180;
        p->mAcch.m_flags=dBgS_Acch::WATER_IN;
        swimHalf(0,1,0);
        check(strokeStarts,1,0,"fresh restart");
    }
}
static void swimChecks() {
    riverExit();
    restartSwim();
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
