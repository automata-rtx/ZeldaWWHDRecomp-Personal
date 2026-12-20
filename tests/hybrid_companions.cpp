// Offline companion movement. Production actor slices are supplied by hybrid_companions.ps1.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <initializer_list>
#include <type_traits>
#include "d/fork_hybrid.h"

using BOOL = int;
using f32 = float;
using f64 = double;
using u8 = unsigned char;
using s32 = int;
using s8 = signed char;
using s16 = short;
using u32 = unsigned;
template<class T> using be = T;
constexpr int TRUE = 1, FALSE = 0;
static unsigned mode = 1;
extern "C" {
unsigned wwhd_fork_hybrid() { return mode; }
unsigned wwhd_t60_step_counter, wwhd_t60_steps = 2, wwhd_t60_tick30, wwhd_t60_first;
float wwhd_t60_dt = .5f;
}
struct Vec {
    float x = 0, y = 0, z = 0;
    void set(float a,float b,float c) { x=a;y=b;z=c; }
};
using cXyz = Vec;
struct Actor;
struct ProcFunc_l { short d=0, i=-1; u32 f=0; };
struct Cylinder { int co=0x75, gCo=0, tg=5; };
static Vec carry;
static int rotation;
static float stick;
static short stickYaw;
static bool launchEdge, cancelEdge, returnEdge;
static void transform(Vec& p) {
    const Vec start=p;
    if(rotation==1) { p.x=start.z; p.z=-start.x; }
    if(rotation==2) { p.x=-start.y; p.y=start.x; }
    p.x+=carry.x; p.y+=carry.y; p.z+=carry.z;
}
static int oldCarry, newCarry, boards, bodies, takes, clips;
static unsigned boardStep;
static bool trackDeck;
static void boardDeck();
static void rideDeck(Vec&,unsigned);
static Vec owed[2], extraPush[2], clipping[2], center;
static unsigned process = 1;
static const void *expectedCyl, *expectedStatus;
using daNpc_Md_c = Actor;
using daNpc_Cb1_c = Actor;
static Actor* controlled;
static Actor* dComIfGp_getPlayer(int slot) { assert(!slot); return controlled; }
static float cM_ssin(short yaw) { return yaw == 0 ? 0.f : yaw<0?-1.f:1.f; }
static short cM_atan2s(float x,float z) { return short(std::atan2(x,z)*(32768./3.141592653589793)); }
static float cM_scos(short yaw) { return yaw == 0 ? 1.f : 0.f; }
static int dComIfG_Bgsp() { return 0; }
struct cBgS_PolyInfo { int mpBgW = 1; bool safe = true, moving = false; int special=0; };
namespace gabi {
template<class T> T call(unsigned addr, int, cBgS_PolyInfo* p) {
    if (addr == 0x02008254) return p->safe;
    assert(addr == 0x024EEABC);
    return p->moving;
}
template<class T> T load(unsigned address) {
    if(address==0x300e) return 0x39; // physical carrier
    if(address==0x332a) return 0;
    if(address==0x1004) return process;
    if(address==0xa9) return T(rotation ? 0x024EE708 : 0x024EE76C);
    assert(address==0x1810); return process;
}
template<class T> T call(unsigned addr,int port) {
    assert(!port && t60::dt()==.5f);
    if(addr==0x020079B4) return stick;
    if(addr==0x02007898) return launchEdge;
    if(addr==0x020078BC) return cancelEdge;
    assert(addr==0x02007840); return returnEdge;
}
void call(unsigned addr,int,cBgS_PolyInfo* p,unsigned,Vec* old,unsigned,unsigned) {
    assert(addr==0x024EF968 && p->safe && p->moving && t60::dt()==.5f);
    ++oldCarry;
    if (trackDeck) rideDeck(*old,0x1300); else transform(*old);
}
void call(unsigned addr,int,cBgS_PolyInfo* p,Actor*) {
    assert(addr==0x024EFBC0 && p->safe && t60::dt()==.5f);
    boardStep = t60_step_counter();
    if (trackDeck) boardDeck();
    ++boards;
}
template<class T> struct Local { T v{}; T* get() { return &v; } T* operator->(){ return &v; } };
static float fmuls_ppc(float a,float b){return a*b;}
static float fadds_ppc(float a, float b) { return a+b; }
static float fsubs_ppc(float a, float b) { return a-b; }
static unsigned ea(const void* p) {
    return p==expectedStatus ? 0x1800 : p==expectedCyl ? 0x1900 : 0x1000;
}
static int guest_str(const char*) { return 0; }
}
static unsigned wwhd_t60_exec_proc=0x1000;
#include "d/fork_passenger_motion.h"
static fork60::passengers::Motion history;
static struct Deck {
    unsigned pm_base=1,m_flags=1,m_crr_func=0x024EE76C,m_id=9;
    short m_diff_shape_angle_y=0;
    struct Matrix { float m[3][4]={{1,0,0,0},{0,1,0,0},{0,0,1,0}}; } mCurMtx,mOldMtx;
} deck;
static void boardDeck() {
    assert(history.board(0x3000,77,&deck,wwhd_t60_exec_proc,0x1550));
}
static void rideDeck(Vec& pos,unsigned point) {
    const auto* from=history.previous(0x3000,77,gabi::ea(&deck),deck.m_id,0x1550,point);
    if (from) history.correct(*from,&deck,[&] {
        pos.x+=deck.mCurMtx.m[0][3]-deck.mOldMtx.m[0][3];
    });
}
static Vec drawn;
static int rigid, blend;
namespace t60nh {
struct Morf { bool live; };
static bool held(Actor*);
static BOOL picture(Actor*,Morf,Morf,Morf){return TRUE;}
struct Keep { bool live; int before; };
static Morf morf1(void*) { return {true}; }
static Morf morf2(void*) { return {true}; }
static void rigidNote(int) { ++rigid; }
static void keep(Keep& k, Morf m) { k = {m.live,blend}; }
static void restore(Keep& k) { if (k.live) blend = k.before; }
}
namespace dBgS_Acch { constexpr unsigned GROUND_HIT=32, GROUND_FIND=64, GROUND_AWAY=256, GRND_NONE=4; }
static void cLib_addCalcAngleS(short*,short,short,short,short);
#include "d/actor/fork_companion.h"
namespace fork60::contact {
extern "C" void wwhd_fork_body(unsigned kind,unsigned cyl,unsigned st,float x,float y,float z,bool ok) {
    assert(kind==Companion && cyl==0x1900 && st==0x1800 && ok && midpoint());
    auto* c = static_cast<const Cylinder*>(expectedCyl);
    assert(c->co==0x75 && !c->gCo && c->tg==5);
    ++bodies; center={x,y,z};
}
extern "C" void wwhd_fork_contact(unsigned st,unsigned id,XZ* part,float* whole) {
    assert(st==0x1800 && id==process && !whole && t60::dt()==.5f);
    const int i=t60::tick30();
    ++takes; owed[i]={part->x,0,part->z};
    *part={extraPush[i].x,extraPush[i].z};
}
extern "C" void wwhd_fork_contact_clip(unsigned st,float x,float z) {
    assert(st==0x1800 && t60::dt()==.5f); ++clips; clipping[t60::tick30()]={x,0,z};
}
}
enum : unsigned { WALK_PLAYER_ACTION=0x02293B5C, JUMP_PLAYER_ACTION=0x02293FA8,
       FLY_PLAYER_ACTION=0x02294160, SEARCH_NPC_ACTION=0x02292C48, WAIT_NPC_ACTION=0x0228EB88,
       CB1_walkPlayerAction=0x022250AC, CB1_jumpPlayerAction=0x02225464,
       CB1_flyPlayerAction=0x0222555C, CB1_waitPlayerAction=0x02224E38, CB1_hitPlayerAction=0x02225388 };
namespace cb1_action { constexpr int ANM_16 = 16; }
static bool eventActive, allowMove = true, flap;
static int status, timer, cbAct_waitPlayerAction;
static constexpr unsigned AT_TYPE_WIND=0x200000;
static constexpr float zeroValueHD=0;
struct dCcD_GObjInf { unsigned mAtType=AT_TYPE_WIND; };
struct Wind {
    bool hit=false;
    Vec point;
    dCcD_GObjInf source;
    struct { Vec mRVec; } mGObjTg;
    bool ChkTgHit() const {return hit;}
    void* GetTgHitObj(){return &source;}
    Vec* GetTgHitPosP(){return &point;}
};
static int shocks, cbExec_flyPlayerAction;
static void dComIfGp_getVibration_StartShock(int n,int,Vec*){assert(n==6); ++shocks;}
static auto mdMain_stickValue(int){return stick;}
static auto CbAction_stickValue(int){return stick;}
static int CbExec_trigA(int){return launchEdge;}
static int md_padTrigRorStart(int){return returnEdge;}
static int CbExec_trigROrStart(int){return returnEdge;}
static void cb1_hitStart(Actor*){assert(false);}
static void md_pmf_load(ProcFunc_l* out,int){out->f=CB1_flyPlayerAction;}
static struct dComIfG_inf_c { struct { int mRStatusForce=0; } play; } game;
static void* dComIfGp_get(){return &game;}
static struct { struct { int mStatus = 16; } mRoom[64]; } cbExec_roomStatus;
static struct { struct { void* get() { return nullptr; } } mpName; } l_staff_name;
static struct Params {
    struct { short mTurnScale=5,mTurnMaxStep=3300,mTurnMinStep=2900,
                   mStickTurnScale=25,mStickTurnMaxStep=32767,mStickTurnMinStep=1; } mWalk;
    short mWalkTurnScale=3,mWalkTurnMaxStep=2300,mWalkTurnMinStep=800;
    float mStickTurnMin=.1f, mGravity=-4, mShockFallHeight=200;
    int mFlapTime=5, mFlyKeepTime=70, mFlyTiltStep=0;
    int mPropellerSpeedMax=20000,mPropellerIdleSpeed=400,mPropellerAccel=2500,mPropellerDecel=200,mLandIdleMax=100;
    float mStickFlySpeedScale=.5f;
    float mFlyGravity=-2.5f,mFlyLandSpeedY=8;
} hio;
static Params& cb1_HIO() { return hio; }
static auto& cbAction_HIO=hio;
static void CbExec_chaseS(int* v,int goal,int step){*v+=std::clamp(goal-*v,-step,step);}
static void dComIfGp_setAStatus(int n){assert(n==6);}
static BOOL CbAction_checkTrigA(int){return launchEdge;}
static BOOL CbAction_checkTrigB(int){return cancelEdge;}
static double CbExec_stickValue(int){return stick;}
static int offFlying;
static void cb1_offFlying(){++offFlying;}
static void cLib_addCalcAngleS(short* v,short goal,short scale,short max,short min) {
    int d=short(goal-*v);
    int n=std::clamp(std::abs(d)/scale,int(min),int(max));
    *v+=std::clamp(d,-n,n);
}
static Params& l_HIO() { return hio; }
static int md_trigA(int) { return flap; }
static int md_trigB(int) {return cancelEdge;}
enum { UNK_3320=1, UNK_3310=2, JA_SE_CV_MD_FLY_END=3 };
static int md_event(){return 0;}
static bool dSv_event_isEventBit(int,int){return false;}
static void dSv_event_onEventBit(int,int){assert(false);}
static int dComIfGp_getReverb(int){return 0;}
static unsigned md_procId(Actor*){return process;}
static int flyEndSounds;
static void mDoAud_monsSeStart_md(int,Vec*,unsigned,int){++flyEndSounds;}
static int& cb1_m_flyingTimer() { return timer; }
static int md_calcTimer(int* p) { assert(t60::dt() == 1); return *p ? --*p : 0; }
static int CbExec_calcTimerS16(int* p) { return md_calcTimer(p); }
static bool cb1_event_runCheck() { return eventActive; }
static bool md_event_runCheck() { return eventActive; }
static int cb1_m_status() { return status; }
static int fopAcM_GetParam(Actor*) { return 4; }
static bool md_roomStatus10(int r) { return cbExec_roomStatus.mRoom[r].mStatus & 16; }
static bool daPy_npc_checkNowPosMove(Actor*, int) { return allowMove; }
static bool CbExec_checkNowPosMove(Actor*, int) { return allowMove; }
static void md_setGroundInfo(Actor*) {}
static void daPy_py_objWindHitCheck(Actor*, void*);
struct Actor {
    struct Model {
        void* get() { return nullptr; }
        Model* operator->(){return this;}
        struct {float mFrame=0;} mFrameCtrl;
    } mpMorf, mpArmMorf, mpWingMorf;
    Vec eyePos, mEyePos;
    struct { Vec position; } attention_info;
    short getStickAngY(int=0){
        if(const auto* c=hybridCompanion::input(this))return c->angle;
        return stickYaw;
    }
    short mWaistRotX=0,mWaistRotY=0,mStickAngY=0;
    float mStickValue=0;
    void lookBackWaist(short angle,float strength){
        assert(t60::dt()==1);
        mWaistRotX+=short(100*strength);
        mWaistRotY+=angle/8;
        shape_angle.y+=short(20*strength);
    }
    void setAttention(bool){eyePos=mEyePos;attention_info.position=eyePos;attention_info.position.y+=10;}
    void setBaseMtx() {
        assert(t60::dt() == 1);
        drawn = current.pos;
        mEyePos=current.pos; mEyePos.y+=50;
        if(!md) setAttention(true);
        ++blend;
        current.pos.x = -999;
    }
    enum { daMdStts_SHIP_RIDE=0x1000, daMdStts_CARRY_ACTION=0x800, daMdStts_UNK4=4, daMdStts_UNK1=1,
           daCbStts_SHIP_RIDE=0x40, daCbStts_NO_CARRY_ACTION=1, daCbStts_TACT=2, daCbStts_MUSIC=16 };
    int mType = 5, mActionStatus = 1, mNpcFlags = 0, actor_status = 0, demoActorID = 0;
    unsigned mBsPcId = 1;
    ProcFunc_l mCurrPlayerActionFunc, mPlayerAction, mCurrNpcActionFunc{0,0,0};
    Cylinder mCyl, mCyl1;
    float mFlyHeight=0;
    int brakes=0, mPropellerSpeed=12000, mLandIdleCount=0;
    short mPropellerAngle=0, driftYaw=0;
    float drift=0;
    void flyAction(BOOL,float,short,BOOL);
    BOOL executeMid();
    void propeller();
    void breaking(){ ++brakes; speedF=std::fmax(0.f,speedF-1); }
    struct { int mCommand = 0; } eventInfo;
    struct { unsigned weight=0xfe; Vec m_cc_move; } mStts;
    Wind mCyl2;
    void objWindHitCheck(Wind*);
    struct Place { Vec pos; struct { short y = 16384; } angle; int roomNo = 1; } current, old, home;
    bool mGroundHit = true;
    Vec speed, mSlideSpeed, mWindVelocity;
    float mFallDist = 0, speedF = 8, gravity = 4, maxFallSpeed = -100, mBasePosY = 1500;
    Vec shape_angle;
    int lands = 0, tevStr = 0, mActionTimer = 0, m3144 = 0, expiries = 0;
    float floor = 0, wall = 1e9f, edge = 1e9f;
    struct Ground {
        Actor* a;
        cBgS_PolyInfo m_gnd{};
        int m_flags = 32, checks = 0, clips = 0;
        float from = 0, height = 0, m_ground_up_h=0;
        bool water = false;
        bool ChkGroundHit() { return m_flags & 32; }
        bool ChkWallHit() {return clips!=0;}
        bool ChkWaterIn() { return water; }
        float GetGroundH() { return height; }
        void CrrPos(int) {
            ++checks;
            from = a->old.pos.x;
            auto& p = a->current.pos;
            if (trackDeck) history.probe(0x1550,0x1314);
            if (ChkGroundHit() && m_gnd.moving && m_gnd.safe) {
                if (trackDeck) rideDeck(p,0x1314); else transform(p);
                ++newCarry;
            }
            m_flags = 0;
            if (p.x > a->wall) { p.x = a->wall; ++clips; }
            height = p.x <= a->edge ? a->floor : -1e9f;
            if (p.y < height) { p.y = height; a->speed.y = 0; m_flags = 32; }
        }
    } mAcch{this};
    bool checkStatus(int mask) { return status & mask; }
    void checkLanding();
    Vec dust;
    void md_setSimpleLand(int, Vec* p, Vec*, float, float, float, int*, int*, int) { ++lands; dust=*p; }
    static constexpr int ACTION_ONGOING_1=1;
    int mAnmEnd=0, animation=-1;
    bool returned=false;
    double commandStick=-1;
    short commandAngle=0;
    bool commandCancel=false;
    void mdImpact(bool);
    void makarReturn();
    BOOL hitPlayerAction(void*);
    BOOL returnLinkCheck();
    BOOL flyCheck();
    void setPlayerAction(ProcFunc_l* fn,void*){mPlayerAction=*fn;}
    void setAnm(int n) {animation=n;}
    void cb1_setPlayerActionPmf(Actor*, int, void*) { mPlayerAction.f = CB1_waitPlayerAction; }
    BOOL calcFlyingTimer();
    BOOL jumpPlayerAction(void*);
    int mEffectStatus=0;
    BOOL mdFlap();
    void cbClose();
    void mdClose();
    bool md;
    Actor(bool medli, int action) : md(medli) {
        controlled = this;
        mPlayerAction.f = action==1 ? CB1_walkPlayerAction : action==2 ? CB1_jumpPlayerAction : CB1_flyPlayerAction;
        mCurrPlayerActionFunc.f = action==1 ? WALK_PLAYER_ACTION : action==2 ? JUMP_PLAYER_ACTION : FLY_PLAYER_ACTION;
        actor_status = md ? 0x31 : 0x32;
        if(action==3) {mActionStatus=2; m3144=hio.mFlyKeepTime;}
        if (!md) gravity = -4;
        if (action != 1) { mGroundHit = false; mAcch.m_flags = 0; }
    }
    void mid();
    void close();
};
static void fopAcM_posMove(Actor* a, Vec* push) {
    auto& p = a->current.pos;
    p.x += a->speed.x; p.y += a->speed.y; p.z += a->speed.z;
    p.x += push->x; p.y += push->y; p.z += push->z;
}
static void fopAcM_posMoveF(Actor* a, Vec* push) {
    a->speed.x = a->speedF * cM_ssin(a->current.angle.y);
    a->speed.z = a->speedF * cM_scos(a->current.angle.y);
    a->speed.y += a->gravity;
    if (a->speed.y < a->maxFallSpeed) a->speed.y = a->maxFallSpeed;
    fopAcM_posMove(a, push);
}
static void daPy_py_objWindHitCheck(Actor* a, void* c) {a->objWindHitCheck(static_cast<Wind*>(c));}
static void cXyz_mi(Vec* a,Vec* out,Vec* b){*out={a->x-b->x,a->y-b->y,a->z-b->z};}
static void cXyz_ml(Vec* a,Vec* out,float f){*out={a->x*f,a->y*f,a->z*f};}
static void PSVECScale(Vec* a,Vec* out,float f){cXyz_ml(a,out,f);}
static float PSVECSquareMag(Vec* p){return p->x*p->x+p->y*p->y+p->z*p->z;}
static float std_sqrtf(float x){return std::sqrt(x);}
namespace cb1_execute { constexpr int JA_SE_CV_CB_LANDING=1; }
static int sounds;
static Actor* executingLanding;
static Vec landedAt;
static void cb1_monsSeStart(Actor*,int,int){++sounds;}
static cBgS_PolyInfo* cb1_gnd(Actor* a){return &a->mAcch.m_gnd;}
static int cb1_GetSpecialCode(void* p){return static_cast<cBgS_PolyInfo*>(p)->special;}
static void cb1_setSimpleLand(void*,Vec* pos,Vec*,float,float,float,int*,int*,int){
    landedAt=*pos; ++executingLanding->lands;
}
static void cLib_chaseAngleS(float*,int,int){}
constexpr unsigned action_landPlayer=0x02294838, action_jumpPlayer=JUMP_PLAYER_ACTION;
#define MD_SET_PLAYER_ACTION(action) (mCurrPlayerActionFunc.f=action)
#include "actors.inc"
#undef MD_SET_PLAYER_ACTION
// Execute the actual whole-frame latch with a synthetic guest view of
// old.pos, the process ID, speed.y and the frame counter.
static Actor* executing;
static unsigned frame, oldWords[5];
namespace gabi {
template<class T> static T* at(unsigned address) {
    if constexpr (std::is_same_v<T,float>) {
        assert(address == 0x1340);
        return &executing->speed.y;
    } else {
        if (address == 0x101FF558) return &frame;
        if (address == 0x1004) return &executing->mBsPcId;
        assert(address >= 0x1300 && address < 0x1314);
        return &oldWords[(address-0x1300)/4];
    }
}
}
namespace t60wc { static void note(unsigned) {} }
namespace t60nh { static bool held(Actor* a) { return !t60::tick30() && (a->actor_status & 0x2000); } }
static void t60w_picture_step(unsigned) {}
static void t60py_swap_begin() {}
static void t60py_swap_end() {}
static bool t60pic_on() { return frame%2; }
#include "guard.inc"
void Actor::mid() {
    ++wwhd_t60_step_counter;
    wwhd_t60_first = 1; wwhd_t60_tick30 = 0; wwhd_t60_dt = .5f;
    old = current;
    executing = executingLanding = this;
    expectedCyl = md ? &mCyl1 : &mCyl;
    expectedStatus = &mStts;
    process=mBsPcId;
    ++frame;
    memcpy(oldWords, &old.pos, sizeof(Vec));
    t60w::Guard<Actor> guard(this,t60nh::Logic<Actor>::kOps);
    assert(guard.skip);
    assert(executeMid());
}
void Actor::close() {
    ++wwhd_t60_step_counter;
    wwhd_t60_first = 0; wwhd_t60_tick30 = 1; wwhd_t60_dt = .5f;
    executing = executingLanding = this;
    expectedCyl = md ? &mCyl1 : &mCyl;
    expectedStatus = &mStts;
    process=mBsPcId;
    old = current;
    memcpy(oldWords, &old.pos, sizeof(Vec));
    t60w::Guard<Actor> guard(this,t60nh::Logic<Actor>::kOps);
    assert(!guard.skip);
    memcpy(&old.pos, oldWords, sizeof(Vec));
    guard.model = true;
    if (md) mdClose(); else cbClose();
    assert(t60::dt() == 1);
    if (eventActive || (mNpcFlags & 1)) return;
    auto dispatch = hybridCompanion::dispatchFor(this,md ? mCurrPlayerActionFunc : mPlayerAction);
    if(controlled!=this) return;
    if(const auto* cmd=hybridCompanion::input(this)) {
        commandStick=md?md_stickValue(this):cb1_stickValue(this);
        commandAngle=cmd->angle;
        commandCancel=hybridCompanion::pressed(this,false,true);
        if(!md) makarReturn();
    }
    if(md && mCurrPlayerActionFunc.f==JUMP_PLAYER_ACTION) mdImpact(false);
    if(md && mCurrPlayerActionFunc.f==0x02293DDC) mdImpact(true);
    if(!md && mPlayerAction.f==CB1_hitPlayerAction) hitPlayerAction(nullptr);
    if (md && controlled==this && mCurrPlayerActionFunc.f == FLY_PLAYER_ACTION) mdFlap();
    if (!md && controlled==this && mPlayerAction.f == CB1_flyPlayerAction) propeller();
    if (!md && controlled==this && mPlayerAction.f == CB1_jumpPlayerAction) jumpPlayerAction(nullptr);
    returned=md?returnLinkCheck():bool(mNpcFlags&1);
}

static void run(bool md) {
    Actor walk(md,1);
    walk.current.pos.x = 30000;
    walk.speedF = 5.3f;
    if (!md) walk.mSlideSpeed.z = 1.25f;
    float x = 30000;
    for (int i = 0; i < 256; ++i) {
        int before = rigid;
        walk.mid();
        assert(rigid == before+1 && !blend && drawn.x == walk.current.pos.x && t60::dt() == .5f);
        assert(walk.current.pos.x == x + 2.65f && walk.mAcch.ChkGroundHit());
        assert(walk.mAcch.checks == i*2+1 && walk.speed.y == 0);
        assert(walk.current.pos.z == (i+.5f)*walk.mSlideSpeed.z);
        walk.close();
        assert(walk.mAcch.from == x + 2.65f && walk.old.pos.x == x);
        x += 5.3f;
        assert(walk.current.pos.x == x && walk.speed.x == 5.3f);
        assert(walk.current.pos.z == (i+1)*walk.mSlideSpeed.z);
        if (!md) assert(walk.mFallDist == (i+1)*4);
    }
    Actor jump(md,2);
    jump.current.pos.y = 200;
    jump.speed.y = 19;
    for (int i = 1; i <= 24; ++i) {
        float t = .5f*i;
        if (i%2) jump.mid(); else jump.close();
        assert(jump.speed.y == 19-4*t);
        assert(jump.current.pos.y == 200+17*t-2*t*t);
        assert(jump.current.pos.x == 8*t);
        assert(!jump.mAcch.ChkGroundHit());
    }
    // Segment x=0..4..8. The wall disappears immediately after the first check.
    for (float wall : {3.f,6.f,8.01f}) {
        Actor a(md,1);
        a.wall = wall;
        a.mid();
        assert(a.mAcch.clips == (wall < 4));
        if (wall < 4) a.wall = 1e9f;
        a.close();
        assert(a.mAcch.clips == (wall < 8));
        assert(a.current.pos.x == (wall < 4 ? 7 : wall < 8 ? 6 : 8));
    }
    // At y=3, v=-6 the half and full descents are 4.5 and 10.
    for (float y : {3.f,7.f,10.25f}) {
        Actor a(md,2);
        a.speed.y = -6;
        a.current.pos.y = y;
        if (y == 3) a.edge = 4.25f; // brief landing if allowed to run on
        a.mid();
        assert(a.mAcch.ChkGroundHit() == (y < 4.5f) && a.lands == 0);
        a.close();
        assert(a.mAcch.ChkGroundHit() == (y < 10) && a.lands == (y < 10));
        assert(a.current.pos.x == (y == 3 ? 4 : 8));
        assert(a.current.pos.y == (y < 10 ? 0 : .25f));
        if (y < 10) {
            a.speedF = 0;
            a.mid(); a.close();
            assert(a.lands == 1);
        }
    }
    Actor fly(md,3);
    fly.gravity = md ? 1 : 0;
    fly.maxFallSpeed = md ? 10 : -10;
    fly.current.pos.y = 100;
    fly.speed.y = 3;
    timer = md?100:5;
    for (int n=0; n<6; ++n) {
        const float y = fly.current.pos.y;
        const float v = fly.speed.y;
        fly.mid();
        assert(fly.current.pos.y == y+.5f*v+(md ? .375f : 0));
        assert(timer == (md ? 100-n : 5-n));
        launchEdge = flap = n == 0;
        fly.close();
        launchEdge = false;
        assert(fly.current.pos.y == y+v+int(md) && fly.old.pos.y == y);
        if (md) {
            assert(fly.mActionTimer == 5-n && fly.m3144 == 70-n);
        } else {
            assert(fly.expiries == (n >= 4));
            fly.gravity = 0;
        }
    }
    Actor gate(md,1);
    auto blocked = [&] { gate.mid(); assert(gate.mAcch.checks == 0 && gate.current.pos.x == 0); };
    mode = 0; blocked(); mode = 2; blocked(); mode = 1;
    gate.actor_status = 0x2000; blocked(); gate.actor_status = 0;
    gate.mNpcFlags = 1; blocked(); gate.mNpcFlags = 0;
    gate.eventInfo.mCommand = 1; blocked(); gate.eventInfo.mCommand = 0;
    status = md ? 0x1000 : 0x40; blocked(); status = md ? 0x800 : 1; blocked(); status = 0;
    eventActive = true; blocked(); eventActive = false;
    controlled = nullptr; blocked(); controlled = &gate;
    gate.mAcch.m_gnd.safe = false; blocked(); gate.mAcch.m_gnd.safe = true;
    gate.mid(); allowMove = false; gate.close(); allowMove = true;
    assert(gate.current.pos.x == 4);
    gate.mid(); gate.current.angle.y = 0; gate.close();
    assert(gate.current.pos.x == 8 && gate.current.pos.z == 4);
    gate.mid(); ++gate.mBsPcId; gate.close();
    assert(gate.current.pos.z == 16);
    gate.mid(); gate.current.pos.z = 80; allowMove = false; gate.close(); allowMove = true;
    assert(gate.current.pos.z == 80);
    Actor order(md,1);
    order.mid();
    controlled = nullptr;
    order.mStts.m_cc_move.x = -2;
    order.close();
    assert(order.current.pos.x == 4 && order.mAcch.checks == 1);
    Actor scripted(md,1);
    scripted.mid(); scripted.actor_status = 0x2000; scripted.current.pos.x = 91;
    // A holder skips the free mover entirely. Release on the next frame.
    ++wwhd_t60_step_counter;
    scripted.actor_status = 0; scripted.mid(); scripted.close();
    assert(scripted.current.pos.x == 99);
    Actor cap(md,2);
    cap.speed.y = -99;
    cap.current.pos.y = 110;
    cap.mid(); assert(cap.mAcch.checks == 1 && cap.current.pos.y==60 && cap.speed.y==-100);
    cap.close(); assert(cap.current.pos.y == 10 && cap.speed.y == -100);
    // Limit reached at t=.75. Only the first .75 of the interval has
    // curvature. The second half must finish at exactly one capped move.
    Actor lateCap(md,2);
    lateCap.speed.y=-97;
    lateCap.current.pos.y=200;
    lateCap.mid();
    assert(lateCap.speed.y==-99 && lateCap.current.pos.y==150.25f);
    lateCap.close();
    assert(lateCap.speed.y==-100 && lateCap.current.pos.y==100);
    if (md) {
        Actor stair(true,1);
        stair.floor = -29;
        stair.mid(); assert(stair.current.pos.y == -29 && stair.mAcch.ChkGroundHit());
        stair.close(); assert(stair.current.pos.x == 8 && stair.current.pos.y == -29);
    }
}
static void stepDownBoarding() {
    for (bool early : {true,false}) for (bool carrierFirst : {true,false})
    for (bool leaveNow : {true,false}) {
        Actor a(true,1);
        boards=oldCarry=newCarry=0;
        trackDeck=true;
        history.reset(deck.m_id);
        if (!early) a.mid();
        a.mAcch.m_flags=0;
        a.mAcch.m_gnd.moving=true;
        a.floor=-29;
        auto& deckX=deck.mCurMtx.m[0][3];
        deckX=carrierFirst ? 3 : 0;
        if (early) a.mid(); else a.close();
        assert(a.current.pos.y==-29 && a.mAcch.ChkGroundHit());
        assert(boards==1 && boardStep==t60_step_counter());
        assert((a.mAcch.m_flags & dBgS_Acch::GROUND_FIND) && !(a.mAcch.m_flags & dBgS_Acch::GROUND_AWAY));
        // A later carrier has already lost its Move flag by the next
        // sweep. Only the boarding sample can supply that displacement.
        deckX+=3;
        deck.mOldMtx=deck.mCurMtx; // no displacement available outside history
        if (leaveNow) a.edge=-1;
        if (early) a.close(); else a.mid();
        assert(a.current.pos.x==(early ? 11 : 15) && oldCarry==1 && newCarry==1);
        assert(deck.mOldMtx.m[0][3]==deckX);
        assert(a.mAcch.ChkGroundHit()!=leaveNow);
        if (leaveNow) deckX+=7;
        a.edge=-1;
        if (early) a.mid(); else a.close();
        assert(!a.mAcch.ChkGroundHit() && boards==1);
        if (leaveNow) assert(oldCarry==1 && newCarry==1 && a.current.pos.x==(early ? 15 : 19));
        a.edge=100;
        a.floor=-50;
        if (early) a.close(); else a.mid();
        assert(boards==2 && a.current.pos.y==-50);
        trackDeck=false;
    }
    for (bool early : {true,false}) for (int control : {0,1,2,3}) {
        Actor a(true,1);
        boards=0;
        if (!early) a.mid();
        a.mAcch.m_flags=0;
        a.mAcch.m_gnd.moving = control!=0;
        a.mAcch.m_gnd.safe = control!=1;
        a.floor=control==2 ? -33 : control==3 ? 1 : -29;
        if (early) a.mid(); else a.close();
        assert(!boards); // static, invalid, too low, or already resolved by Acch
    }
    for (unsigned other : {0u,2u}) {
        mode=other;
        Actor a(true,1);
        boards=0;
        a.mAcch.m_flags=0;
        a.mAcch.m_gnd.moving=true;
        a.floor=-29;
        a.mid();
        assert(a.current.pos.x==0 && !boards);
        a.close();
        assert(a.current.pos.x==8 && a.current.pos.y==-29 && !boards);
    }
    mode=1;
}
static void handoff(bool md) {
    Actor a(md,1);
    a.mStts.m_cc_move={2,0,-4};
    a.wall=4.5f;
    bodies=takes=clips=0;
    extraPush[0]={.5f,0,0};
    extraPush[1]={-.25f,0,1};
    a.mid();
    assert(a.mStts.weight==0xfe && bodies==1 && takes==1 && clips==1);
    assert(center.x==4.5f && center.z==-2 && clipping[0].x==-1);
    a.wall=1e9f;
    a.close();
    assert(bodies==1 && takes==2 && clips==2 && !clipping[1].x);
    assert(a.current.pos.x==9.25f && a.current.pos.z==-3);
    for(auto p:owed) assert(p.x==1 && p.z==-2);
    assert(a.mStts.m_cc_move.x==2 && a.mStts.m_cc_move.z==-4);
    extraPush[0]=extraPush[1]={};
    Actor idle(md,1);
    idle.mCurrPlayerActionFunc.f=0x02293840;
    idle.mPlayerAction.f=CB1_waitPlayerAction;
    idle.speedF=0;
    idle.mStts.m_cc_move.x=-6;
    idle.mid(); assert(center.x==-3);
    idle.close(); assert(idle.current.pos.x==-6);
    idle.mStts.m_cc_move.x=0;
    idle.mid(); idle.mStts.m_cc_move.x=2; idle.close();
    assert(idle.current.pos.x==-4 && owed[1].x==2);

    // The background service supplies the displacement since this rider's
    // sample. Advance before or after the first boarding check.
    for (bool early:{true,false}) {
        Actor deck(md,1);
        deck.mAcch.m_gnd.moving=true;
        oldCarry=newCarry=0;
        carry={early ? 3.f : 0.f,0,0};
        deck.mid();
        assert(deck.current.pos.x==(early ? 7 : 4));
        carry={3,0,0};
        deck.close();
        assert(deck.current.pos.x==(early ? 14 : 11));
        assert(deck.old.pos.x==(early ? 6 : 3));
        assert(deck.mAcch.from==(early ? 10 : 7));
        assert(oldCarry==2 && newCarry==2 && !clipping[1].x);
        deck.edge=-100;
        deck.mid(); assert(!deck.mAcch.ChkGroundHit());
        deck.close();
        assert(oldCarry==3 && newCarry==3);
        carry={};
    }
    Actor changed(md,1);
    changed.mid(); changed.current.pos.x=120; changed.close();
    assert(changed.current.pos.x==120);
    changed.mid(); eventActive=true; changed.close(); eventActive=false;
    assert(changed.current.pos.x==124);
    changed.mid(); changed.close(); assert(changed.current.pos.x==132);
    changed.mid();
    changed.mCurrPlayerActionFunc.f=0x02293840;
    changed.mPlayerAction.f=CB1_waitPlayerAction;
    changed.close(); assert(changed.current.pos.x==136);
    Actor hit(md,2);
    hit.mCurrPlayerActionFunc.f=0x02293DDC;
    hit.mPlayerAction.f=CB1_hitPlayerAction;
    hit.current.pos.y=30; hit.speed.y=20; hit.speedF=10;
    hit.mid(); assert(hit.current.pos.x==5 && hit.current.pos.y==38.5f);
    hit.close(); assert(hit.current.pos.x==10 && hit.current.pos.y==46);
    Actor board(md,2);
    board.current.pos.y=3; board.speed.y=-6;
    board.mAcch.m_gnd.moving=true;
    oldCarry=newCarry=0;
    carry={3,0,0};
    board.mid(); assert(!oldCarry && !newCarry && board.current.pos.x==4);
    board.close(); assert(oldCarry==1 && newCarry==1 && board.current.pos.x==7 && board.lands==1);
    carry={};
    Actor invalid(md,1);
    invalid.mCurrPlayerActionFunc.i=invalid.mPlayerAction.i=0;
    invalid.mid(); assert(!invalid.mAcch.checks);
    invalid.mCurrPlayerActionFunc.i=invalid.mPlayerAction.i=-1;
    invalid.mActionStatus=-1;
    invalid.mid(); assert(!invalid.mAcch.checks);
    invalid.mActionStatus=1;
    invalid.current.roomNo=-1;
    invalid.mid(); assert(!invalid.mAcch.checks);
    invalid.current.roomNo=1;
    cbExec_roomStatus.mRoom[1].mStatus=0;
    invalid.mid(); assert(!invalid.mAcch.checks);
    cbExec_roomStatus.mRoom[1].mStatus=16;
    invalid.mid(); invalid.close();
    assert(invalid.mAcch.checks==2 && invalid.current.pos.x==8);
}
static void descent() {
    for(float y:{2.f,4.f,6.f,8.125f}) {
        Actor a(false,3);
        a.speed.y=-8; a.gravity=0; a.maxFallSpeed=-15;
        a.mPropellerSpeed=400;
        a.current.pos.y=y;
        boards=0; timer=450;
        a.mid();
        assert(a.mAcch.ChkGroundHit()==(y<4) && timer==450 && !a.brakes);
        a.close();
        assert(a.brakes==(y<8) && timer==(y<8 ? 450 : 449));
        assert(a.mFlyHeight==-std::min(y,8.f) && a.mAcch.ChkGroundHit()==(y<8));
        assert(boards==(y<4));
    }
    for(int special:{0,1}) for(bool brief:{false,true}) {
        Actor a(false,3);
        a.mActionStatus=3; a.speed.y=-6; a.current.pos.y=3;
        a.mFallDist=198;
        a.mAcch.m_gnd.special=special;
        if(brief) a.edge=4.25f;
        sounds=0;
        a.mid(); assert(a.mAcch.ChkGroundHit() && !a.lands);
        a.close();
        assert(a.mAcch.ChkGroundHit()!=brief && a.mActionStatus==4 && a.brakes==1);
        assert(a.lands==1-special && sounds==1-special);
        if(!special) assert(a.speed.y==8 && landedAt.x==4 && landedAt.y==0);
        a.mid(); a.close();
        assert(a.lands==1-special && sounds==1-special);
    }
    Actor medli(true,3);
    medli.gravity=1; medli.maxFallSpeed=-10; medli.speed.y=-6;
    medli.current.pos.y=2;
    timer=100;
    medli.mid(); assert(timer==100); medli.close();
    assert(medli.current.pos.x==4 && medli.lands==1 && !timer && medli.mCurrPlayerActionFunc.f==0x02294838);
    Actor ceiling(true,3);
    timer=100;
    ceiling.current.pos.y=1499; ceiling.speed.y=8; ceiling.gravity=1; ceiling.maxFallSpeed=10;
    ceiling.mid(); assert(ceiling.current.pos.y==1500 && ceiling.speed.y==8.5f);
    ceiling.close();
    assert(ceiling.current.pos.y==1500 && ceiling.speed.y==9);
    Actor canceled(false,3);
    canceled.mActionStatus=3; canceled.speed.y=-6; canceled.current.pos.y=2;
    canceled.mid(); eventActive=true; canceled.close(); eventActive=false;
    assert(!canceled.lands && !canceled.brakes && canceled.current.pos.x==4);
    canceled.mAcch.m_flags=0; canceled.current.pos.y=7; canceled.speed.y=-6;
    canceled.mid(); canceled.close();
    assert(canceled.lands==1 && canceled.speed.y==8 && canceled.mActionStatus==4);
    Actor residual(true,1);
    status=Actor::daMdStts_UNK4;
    residual.mWindVelocity.x=4;
    residual.mid(); assert(residual.current.pos.x==5 && residual.mWindVelocity.x==2);
    residual.close(); assert(residual.current.pos.x==10 && residual.mWindVelocity.x==2);
    residual.mCyl2.hit=true;
    residual.mid(); assert(residual.mAcch.checks==3);
    residual.close(); assert(residual.mAcch.checks==4);
    residual.mCyl2.mGObjTg.mRVec.x=12;
    const float start=residual.current.pos.x;
    residual.mid(); assert(residual.current.pos.x==start+6 && residual.mWindVelocity.x==4);
    residual.close(); assert(residual.current.pos.x==start+12 && residual.mWindVelocity.x==4);
    status=0;
}
static void shortContact(bool md) {
    for (bool hit : {false,true}) for(bool miss : {false,true}) {
        Actor a(md,2);
        a.current.pos.y=3; a.speed.y=-6;
        a.edge=miss ? 4.75f : 5.25f;
        a.mBasePosY=199.75f;
        if(hit) {
            a.mCurrPlayerActionFunc.f=0x02293DDC;
            a.mPlayerAction.f=CB1_hitPlayerAction;
            a.mStts.m_cc_move.x=2;
        } else if(md) {
            status=Actor::daMdStts_UNK4;
            a.mWindVelocity.x=4;
        } else {
            a.mSlideSpeed.x=2;
            a.mFallDist=198;
        }
        sounds=shocks=0;
        a.mid();
        assert(a.current.pos.x==5 && a.mAcch.ChkGroundHit()!=miss);
        a.close();
        // Only forward motion stops on contact. The other half of the
        // independent displacement moves the actor beyond the ledge.
        assert(a.current.pos.x==(miss?10:6) && !a.mAcch.ChkGroundHit());
        assert(!shocks); // the checked floor, not the lower closing position
        assert(a.lands==int(!miss && (md||!hit)));
        if(!miss) {
            assert(!a.speedF);
            if(md) {
                assert(a.dust.x==5 && a.dust.y==0);
                assert(a.mActionStatus==2 && a.animation==(hit?15:14));
            } else if(hit) assert(a.returned);
            else assert(sounds==1 && landedAt.x==5 && a.mPlayerAction.f==CB1_waitPlayerAction);
        } else assert(!a.returned && a.speedF==8);
        int count=a.lands;
        a.mid(); a.close();
        assert(a.lands==count && !hybridCompanion::input(&a));
        status=0;
    }
    Actor flight(md,3);
    flight.current.pos.y=2; flight.gravity=md?1:0; flight.maxFallSpeed=-10;
    flight.speed.y=-6; flight.edge=md?5.25f:4.25f;
    if(md) flight.mStts.m_cc_move.x=2;
    else flight.mPropellerSpeed=12000;
    timer=md?2:1;
    flight.mid(); assert(flight.mAcch.ChkGroundHit() && timer==(md?2:1));
    flight.close(); assert(!flight.mAcch.ChkGroundHit() && !timer);
    if(md) assert(flight.lands==1 && flight.mCurrPlayerActionFunc.f==0x02294838);
    else assert(flight.brakes==1 && flight.expiries==1 && flight.gravity==0);
}
static void gust() {
    status=Actor::daMdStts_UNK4;
    for(float source:{5.f,8.f,9.f}) {
        Actor a(true,1);
        a.mCyl2.hit=true;
        a.mCyl2.point.x=source;
        // x=8 before the gust. The source at 5 reverses direction
        // relative to both the starting and halfway positions.
        float v=source<8 ? 1 : source>8 ? -1 : 0;
        bodies=takes=0;
        a.mid();
        assert(a.mWindVelocity.x==v && a.current.pos.x==4+.5f*v);
        assert(bodies==1 && takes==1 && center.x==a.current.pos.x);
        a.close();
        assert(takes==2 && a.current.pos.x==8+v && a.mWindVelocity.x==v);
    }
    Actor shove(true,1);
    shove.mCyl2.hit=true;
    shove.mCyl2.point.x=10;
    shove.mStts.m_cc_move.x=2;
    extraPush[0].x=1;
    shove.mid(); assert(shove.current.pos.x==6.5f);
    shove.close(); assert(shove.current.pos.x==12 && shove.mWindVelocity.x==1);
    extraPush[0]={};
    Actor wall(true,1);
    wall.mCyl2.hit=true; wall.mCyl2.point.x=7;
    wall.wall=2; wall.mid(); assert(wall.current.pos.x==2 && wall.mWindVelocity.x==1);
    wall.wall=100; wall.close();
    assert(wall.current.pos.x==5.5f && wall.mWindVelocity.x==-1);
    Actor nonWind(true,1);
    nonWind.mCyl2.hit=true; nonWind.mCyl2.source.mAtType=0;
    nonWind.mid(); nonWind.close(); assert(nonWind.current.pos.x==8);
    status=0;
}
static void carriers(bool md) {
    // Quarter turn per sample about (0,0) maps (x,z) to (z,-x).
    for(bool wall:{false,true}) for(bool early:{false,true}) {
        Actor deck(md,1);
        deck.current.pos={2,0,3};
        deck.mAcch.m_gnd.moving=true;
        if(wall) deck.wall=2;
        rotation=early?1:0;
        deck.mid();
        assert(deck.current.pos.x==(wall?2:early?3:6));
        assert(clipping[0].x==(wall?(early?-1:-4):0));
        deck.wall=100; rotation=1;
        deck.close();
        assert(deck.current.pos.x==(early?-6:3));
        assert(deck.current.pos.z==(wall?-6:early?-7:-10));
        assert(deck.old.pos.x==(early?-2:3) && deck.old.pos.z==(early?-3:-2));
        assert(clipping[1].x==0 && clipping[1].z==0);
        rotation=0;
    }
    if(!md) {
        Actor deck(false,3);
        deck.mAcch.m_flags=32; deck.mGroundHit=true;
        deck.mAcch.m_gnd.moving=true;
        deck.gravity=0; deck.maxFallSpeed=-15;
        deck.mid(); assert(deck.current.pos.x==4 && deck.mAcch.ChkGroundHit());
        // Rotate the X axis onto Y. Frame origin stays fixed even
        // though the second sweep starts four units above it.
        rotation=2; deck.close(); rotation=0;
        assert(deck.old.pos.y==0 && deck.current.pos.y==8 && deck.mFlyHeight==8);
    }
}
static void commands(bool md) {
    for(bool first:{false,true}) {
        // A and B are the companion action names. Inject only a single
        // step edge and make the closing native trigger miss a short tap.
        Actor a(md,md?3:2);
        a.current.pos.y=100; a.speed.y=-1; timer=60;
        launchEdge=first; flap=false;
        a.mid(); assert(timer==60 && !a.mActionTimer);
        launchEdge=!first; a.close(); launchEdge=false;
        if(md) {
            assert(timer==59 && a.mActionTimer==5 && a.m3144==70);
            a.mid(); a.close();
            assert(timer==58 && a.mActionTimer==4 && a.m3144==69);
        } else assert(a.mPlayerAction.f==CB1_flyPlayerAction);
        Actor b(md,3);
        b.current.pos.y=100; timer=60;
        cancelEdge=first; b.mid(); cancelEdge=!first; b.close(); cancelEdge=false;
        assert(b.commandCancel && timer==59);
        if(md) assert(b.mCurrPlayerActionFunc.f==JUMP_PLAYER_ACTION);

        // Pressing R while grounded is valid even after support goes
        // away. An earlier press in air cannot borrow later support.
        for(bool earlyGround:{false,true}) {
            Actor back(md,2);
            back.current.pos.y=earlyGround?3:7;
            back.speed.y=-6;
            back.mStts.m_cc_move.x=2;
            if(earlyGround) back.edge=5.25f;
            returnEdge=first; back.mid();
            assert(back.mAcch.ChkGroundHit()==earlyGround);
            returnEdge=!first; back.close(); returnEdge=false;
            assert(back.mAcch.ChkGroundHit()!=earlyGround);
            assert(back.returned==(first==earlyGround));
        }
    }
    for(int second:{0,1,2,3}) {
        Actor walk(md,1);
        walk.current.angle.y=0;
        stick=1; stickYaw=16384;
        walk.mid();
        assert(walk.current.angle.y==(md?1638:1150));
        assert(walk.current.pos.z==4 && walk.eyePos.z==4 && walk.mEyePos.y==50);
        assert(walk.attention_info.position.z==4 && !blend);
        if(second==1) stick=0;
        if(second==2) stickYaw=-16384;
        if(second==3) stickYaw=0;
        walk.close();
        assert(walk.current.pos.z==8 && walk.current.pos.x==0);
        if(second==3) {
            // Diagonal command, one float rounding of sqrt(.5).
            assert(walk.commandAngle==8192 && walk.commandStick==std::sqrt(.5f));
        } else assert(walk.commandStick==(second==0?1.:second==1?.5:0.));
        assert(!hybridCompanion::input(&walk));
    }
    stick=0; stickYaw=0;
    Actor canceled(md,md?3:2);
    timer=200; canceled.current.pos.y=200;
    launchEdge=true; canceled.mid(); launchEdge=false;
    eventActive=true; canceled.close(); eventActive=false;
    assert(canceled.commandStick==-1 && !canceled.mActionTimer && timer==200);
    canceled.mid(); canceled.close();
    assert(canceled.commandStick==0 && !canceled.mActionTimer);
    if(!md) assert(canceled.mPlayerAction.f==CB1_jumpPlayerAction);
    if(md) {
        Actor expire(true,3);
        expire.current.pos.y=100; timer=1; flyEndSounds=0;
        expire.mid(); assert(!flyEndSounds && timer==1);
        expire.close();
        assert(flyEndSounds==1 && !timer && expire.mCurrPlayerActionFunc.f==JUMP_PLAYER_ACTION);
        expire.mid(); expire.close(); assert(flyEndSounds==1);
        Actor mirror(true,1);
        mirror.mCurrPlayerActionFunc.f=0x02294984;
        mirror.mActionStatus=2; mirror.speedF=0;
        mirror.mAcch.m_gnd.moving=true;
        stick=1; stickYaw=16384; carry={3,0,0};
        mirror.mid();
        assert(mirror.mWaistRotX==50 && mirror.mWaistRotY==1024 && mirror.shape_angle.y==10);
        assert(drawn.x==3 && mirror.eyePos.x==3 && !blend);
        mirror.close();
        // The native closing action owns the full update after motion.
        assert(!mirror.mWaistRotX && !mirror.mWaistRotY && !mirror.shape_angle.y);
        assert(mirror.commandAngle==16384 && mirror.current.pos.x==6);
        carry={}; stick=0; stickYaw=0;
    } else {
        for(bool first:{false,true}) {
            Actor lift(false,3);
            lift.current.pos.y=200; lift.mFlyHeight=110;
            timer=80; offFlying=0;
            stick=1; stickYaw=16384; launchEdge=first;
            lift.mid(); assert(lift.mPropellerSpeed==12000 && timer==80);
            stick=0; stickYaw=0; launchEdge=!first;
            lift.close(); launchEdge=false;
            assert(lift.mPropellerSpeed==14500 && lift.mPropellerAngle==14500);
            assert(lift.drift==.25f && lift.driftYaw==16384 && timer==79);
            cancelEdge=first; lift.mid(); cancelEdge=!first;
            assert(lift.mActionStatus==2 && !offFlying);
            lift.close(); cancelEdge=false;
            assert(lift.mActionStatus==3 && offFlying==1 && lift.mPropellerSpeed==14300);
            assert(lift.mpMorf->mFrameCtrl.mFrame==8 && timer==78);
            lift.mid(); lift.close(); assert(offFlying==1 && timer==78);
        }
    }
    Actor held(md,1);
    controlled=nullptr;
    held.actor_status|=0x2000;
    held.current.pos={-40,55,87};
    bodies=takes=0;
    held.mid();
    assert(held.eyePos.x==-40 && held.eyePos.y==105 && held.attention_info.position.z==87);
    assert(drawn.x==-40 && held.current.pos.x==-40 && !blend);
    assert(!bodies && !takes && !held.mAcch.checks);
}
int main() {
    run(true); run(false);
    stepDownBoarding();
    handoff(true); handoff(false); descent();
    shortContact(true); shortContact(false); gust();
    carriers(true); carriers(false);
    commands(true); commands(false);
    std::puts("Medli and Makar movement, contacts, timers and negative controls passed");
}
