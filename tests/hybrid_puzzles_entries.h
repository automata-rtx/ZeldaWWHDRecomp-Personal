// Actual cylinder, portal and pot executes, with synthetic guest services.
#pragma once
#include "d/actor/fork_entry.h"
#include "d/actor/d_a_obj_warpt_t60.h"

struct dComIfG_inf_c {
    struct {
        struct Ref { fopAc_ac_c* p = &player; fopAc_ac_c* get() { return p; } };
        Ref mpPlayerPtr[3];
        struct { Ref mpPlayer; } mPlayerInfo[1];
        struct { int enable{}; } mNextStage;
        struct { int mEventFlag{}, mMode{}; } mEvtCtrl;
        struct { int mLayer{}; char mName[8]{}; } mCurStage;
    } play;
} entryGame;
namespace gabi {
template<> dComIfG_inf_c* at<dComIfG_inf_c>(u32) { return &entryGame; }
struct AutoFrame { explicit AutoFrame(int) {} };
int current_function() { return 0; }
}

namespace entries {
static u8 l_triggerSuppressed;
static int deletes, animations, inits, warps;
struct swc00_class : fopAc_ac_c {};
using cPhs_State = int;
enum { cPhs_ERROR_e, cPhs_COMPLEATE_e };
#define fopAcM_ct(a,t) ((void)0)
int fopAcM_GetParam(fopAc_ac_c* a) { return a->mParameters; }
int daSwc00_getSw1No(swc00_class* a) { return a->mParameters & 255; }
int daSwc00_getSw2No(swc00_class* a) { return (a->mParameters >> 8) & 255; }
int daSwc00_getType(swc00_class* a) { return (a->mParameters >> 16) & 3; }
float fmadds(float a,float b,float c) { return std::fma(a,b,c); }
float fopAcM_searchPlayerDistanceXZ2(fopAc_ac_c* a) {
    auto d = player.current.pos - a->current.pos;
    return d.x*d.x+d.z*d.z;
}
float fopAcM_searchPlayerDistanceY(fopAc_ac_c* a) { return player.current.pos.y-a->current.pos.y; }
void fopAcM_delete(swc00_class*) { CHECK(logbook.on && t60::tick30()); ++deletes; }

struct daWarphr_c : fopAc_ac_c {
    int demoActorID{}, mWarpOrder{}, mEventIdx=9, mDemoEffectSet{};
    struct Emitter { u8* get() { return nullptr; } } mpDemoEmitter;
    cXyz eyePos{};
    int get_return_count(), check_warp();
    bool normal_execute(), _execute();
    void checkOrder(), eventOrder();
    void anim_play(int i) { CHECK(i==2 && t60::tick30()); ++animations; }
    void demo_proc() { CHECK(t60::tick30()); }
    void demo_execute() {}
};
u32 play() { return 1; }
u32 dComIfGp_ea() { return play(); }
u32 saveevent() { return 2; }
u32 eventmanager() { return 3; }
static bool boss, mounted, started, hasShip;
int warphrStageBoss(int i) { CHECK(i==2); return boss; }
int warphrEventBit(void*,int) { return 0; }
void warphrOnEventBit(void*,int bit) { CHECK(t60::tick30() && bit==0x3810); ++logbook.changes; }
void warphrOrderEvent(daWarphr_c* a,int id,int num,int priority,int,int) {
    CHECK(t60::tick30() && a->mWarpOrder==2 && id==9 && num==255 && priority==65535);
    ++logbook.orders;
    gabi::info = u8(num);
    CHECK(queue.order(dEvtType_OTHER_e,10,1,65535,0x1000,0x2000,id));
}
int warphrStartCheck(void*,int) { return started; }
int warphrEndCheck(void*,int) { return 0; }
void cXyz_mi(cXyz* a,cXyz* d,cXyz* b) { *d=*a-*b; }
float warphrSquareMagnitude(cXyz* a) { return PSVECSquareMag(a); }
float warphrSqrt(float v) { return std::sqrt(v); }
namespace warphr {
u32 player(u32) { return 0x2000; }
u32 ship(u32) { return hasShip ? 0x4000 : 0; }
u32 playerStatus(u32) { return mounted ? 0x10000 : 0; }
bool eventRunning(u32) { return logbook.busy; }
cXyz* actorPosition(u32 a) { return &gabi::at<fopAc_ac_c>(a)->current.pos; }
dComIfG_inf_c* game(u32) { return &entryGame; }
enum { JA_SE_OBJ_HL_WAPR_EFF, ID_IT_SP_DEMO20_INDWP00 };
}
int warphrReverb(int) { return 0; }
void warphrLevelSound(int,cXyz*,int,int) { ++logbook.sounds; }
void set_mtx(daWarphr_c*) {}

enum { dEvtCnd_UNK2_e=2 };
int warphrStartCheckName(void*,const char*) { return 0; }
struct SafeName { int vt; u32 text; };
struct {int safeString; u32 mEventAssertFile, mCutNameAssert;} gc_tu;
int l_demoFrame;
struct {int mMonotoneRate, mMonotoneRateSpeed;} l_graphics;
void warphrMonotoneOn() { CHECK(false); }
void warphrMonotoneOff() { CHECK(false); }
int particle(daWarphr_c*,int,int) { CHECK(false); }
namespace warphr {
void assure(SafeName*) {}
struct Effect { u32 mFlags; };
Effect* emitter(u32) { CHECK(false); }
daWarphr_c::Emitter emitterAt(int) { CHECK(false); }
bool equalStrings(u32,u32) { return false; }
}

enum { PROC_INIT_e, PROC_EXEC_e };
enum { MODE_OPEN, MODE_CLOSE, MODE_BREAK_FIRE, MODE_EVENT_WARP, MODE_EVENT_OPEN };
struct WarptBgW { u32 mUseFlags=5; } mesh;
struct WarptPlay { u32 mpPlayer=0x2000, mEventFlags{}; int mBgS{},mEventManager{}; } potPlay;
struct WarptPlayer { u32 mNoResetFlg0{}, mNoResetFlg1{}; } potLink;
struct WarptEmitter { int mPrmColor, mEnvColor; } smoke;
template<class T> T* Warpt_guest(u32 addr) {
    if constexpr (std::is_same_v<T,WarptPlay>) return &potPlay;
    if constexpr (std::is_same_v<T,WarptBgW>) return &mesh;
    if constexpr (std::is_same_v<T,WarptPlayer>) return &potLink;
    if constexpr (std::is_same_v<T,WarptEmitter>) return &smoke;
    if constexpr (std::is_same_v<T,u8>) return reinterpret_cast<u8*>(gabi::at<fopAc_ac_c>(addr));
}
struct {
    bool mNoRide{}, mBreakHutaReq{};
    float mWarpRadius=30;
    int mSmokePrmColorOverride{}, mSmokeEnvColorOverride{};
} l_HIO;
static u8 body;
static bool flying;
struct daObj_Warpt_c : fopAc_ac_c {
    cXyz mLidPos{};
    int mCurMode=MODE_OPEN, mBgW2RegistTimer=0, mStts{},mAcch{};
    struct { u8* value=&body; u8* get() {return value;} operator u8*() {return value;} } mpBodyBgW2;
    struct { u8* mEmitter{}; } mOpenSmokeCallBack,mCloseSmokeCallBack;
    void _ride(fopAc_ac_c*), modeProc(s32,s32), modeEventWarp();
    BOOL _execute();
    bool isSp() { return false; }
    bool spWarp() { CHECK(false); }
    bool normalWarp() { ++warps; return true; }
    void init() { CHECK(mCurMode==MODE_EVENT_WARP); ++inits; }
    void idle() {}
    void setMtx() {}
    void setCollision() {}
    void checkHitSE() {}
    void breakHuta(int) { CHECK(false); }
};
int mode_tbl[]={0,1,2,3,4};
auto Warpt_init(int) { return &daObj_Warpt_c::init; }
auto Warpt_run(int i) { return i==MODE_EVENT_WARP ? &daObj_Warpt_c::modeEventWarp : &daObj_Warpt_c::idle; }
int Warpt_checkPlayerFly(u32,fopAc_ac_c*) { return flying; }
void Warpt_searchPlayerAngleY(daObj_Warpt_c*,u8*) {}
bool Warpt_checkPlayerInCircle(cXyz* pos,float r,float h) {
    auto d=player.current.pos-*pos;
    return std::hypot(d.x,d.z)<r && std::abs(d.y)<h;
}
void Warpt_orderOtherEvent(daObj_Warpt_c*,const char* name,int priority,int) {
    CHECK(t60::tick30() && !std::strcmp(name,"DEFAULT_WARP") && priority==4);
    ++logbook.orders;
    gabi::info=255;
    CHECK(queue.order(dEvtType_OTHER_e,4,1,65535,0x1000,0x2000,11));
}
void Warpt_bgRelease(int*,u8*) { mesh.mUseFlags=0x100; }
int Warpt_getMyStaffId(int*,const char*,int,int) { return 1; }
int Warpt_getMyNowCutName(int*,int) { return 9; }
void Warpt_assert(u8*,int,u8*) { CHECK(false); }
bool warptCutWarp(int) { return true; }
void Warpt_cutEnd(int*,int) { ++logbook.changes; }
bool Warpt_eventEndCheck(int*,const char*) { return false; }
bool warptCustomColor(u32) { return false; }
void warptEmitterColor(int*,u32) { CHECK(false); }
void Warpt_posMoveF(daObj_Warpt_c*,int*) {}
void Warpt_acchCrrPos(int*,int*) {}
void Warpt_calcTimerChar(int* t) { ++animations; if (*t) --*t; }
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-variable"
#include "entries.inc"
#pragma clang diagnostic pop
#undef fopAcM_ct
void reset(fopAc_ac_c& a,int profile) {
    a.mProfName=profile;
    requester=&a;
    queue={}; manager={}; logbook={}; entryGame={};
    player={}; vessel={}; vessel.mProfName=0xa5;
    mounted=hasShip=true;
    flying=started=boss=false;
    deletes=animations=inits=warps=l_triggerSuppressed=0;
    potPlay={}; potLink={}; l_HIO={}; mesh={};
}
void move(fopAc_ac_c& actor,cXyz p) {
    actor.old=actor.current;
    actor.current.pos=p;
}
void scene(int k,int expected) {
    sample(k);
    t60_set_dt(1.f);
    CHECK(queue.mOrderCount==1);
    queue.check();
    CHECK(!queue.mOrderCount && manager.id==expected);
    t60_set_dt(.5f);
}
void cylinder(swc00_class& a,int kind=1,int gate=255) {
    reset(a,0x12a);
    a.mParameters=(kind<<16)|(gate<<8)|23;
    CHECK(daSwc00_Create(&a)==cPhs_COMPLEATE_e);
    CHECK(a.scale.x==16900 && a.scale.y==100);
}
void switches(int phase) {
    for (int kind : {0,1,2,3}) {
        swc00_class a;
        cylinder(a,kind);
        for (int k=0;k<2;++k) {
            move(player,{k==phase?0.f:6.f,0,129.9f});
            sample(k);
            CHECK(daSwc00_Execute(&a));
            CHECK(logbook.writes==int(k && (phase || kind)));
            CHECK(deletes==int(k && kind));
            CHECK(logbook.resets==int(k && !phase && !kind));
        }
    }
    // A chord of length 12 at z=129.9 cuts the circle (half-width
    // sqrt(130^2-129.9^2) ~= 5.10). Both endpoints are outside.
    for (int variant=0;variant<8;++variant) {
        swc00_class a;
        cylinder(a);
        const int end=phase+2;
        for (int k=0;k<=3;++k) {
            sample(k);
            move(player,{k<end?-6.f:6.f, variant==2?100.f:variant==3?-100.f:0.f,
                         variant==1?130.f:129.9f});
            if (k==end) {
                if (variant==4) player.old.pos=player.current.pos; // placement reset
                if (variant==5) ++player.mBsPcId;
                if (variant==6) ++player.current.roomNo;
                if (variant==7) ++a.mBsPcId;
            }
            daSwc00_Execute(&a);
            CHECK(logbook.writes==int(k==3 && !variant));
            CHECK(deletes==logbook.writes);
        }
    }
    // The height slab and radial interval must overlap in time.
    for (bool miss : {false,true}) {
        swc00_class a;
        cylinder(a);
        sample(1); move(player,{-6,miss?120.f:101.f,129.9f}); daSwc00_Execute(&a);
        sample(2); move(player,{6,miss?99.9f:99.f,129.9f}); daSwc00_Execute(&a);
        sample(3); move(player,{10,98,129.9f}); daSwc00_Execute(&a);
        CHECK(logbook.writes==!miss && deletes==!miss);
    }
}
void switchCancel() {
    for (int variant=0;variant<8;++variant) {
        swc00_class a;
        cylinder(a,1,24);
        sample(0); logbook.hold=true; move(player,{0,0,129.9f});
        daSwc00_Execute(&a);
        CHECK(!logbook.writes && !deletes);
        if (variant==0) logbook.hold=false;
        if (variant==1) l_triggerSuppressed=1;
        if (variant==2) ++player.mBsPcId;
        if (variant==3) ++a.mBsPcId;
        if (variant==4) ++player.current.roomNo;
        if (variant==5) { sample(1); sample(2); }
        if (variant==7) entryGame.play.mNextStage.enable=1;
        if (variant==6) { a.scale={1,1,1}; CHECK(daSwc00_Create(&a)==cPhs_COMPLEATE_e); }
        sample(1); move(player,{8,0,129.9f}); daSwc00_Execute(&a);
        CHECK(!logbook.writes && !deletes);
        logbook.hold=true; l_triggerSuppressed=0; entryGame.play.mNextStage.enable=0;
        sample(2); move(player,{9,0,129.9f}); daSwc00_Execute(&a);
        sample(3); move(player,{0,0,129.9f}); daSwc00_Execute(&a);
        CHECK(logbook.writes==1 && deletes==1);
    }
}

void portal(int phase) {
    for (bool retry : {false,true}) {
        daWarphr_c a;
        reset(a,0x6b);
        boss=phase;
        for (int k=0;k<2;++k) {
            sample(k);
            move(vessel,{k==phase ? 0.f : (phase ? -20.f : 20.f),900,499.8f});
            a._execute();
            CHECK(logbook.orders==k && logbook.changes==int(k && !boss));
            CHECK(animations==k && logbook.sounds==k && a.mWarpOrder==2*k);
        }
        // Refusal keeps the existing order alive. Only one acceptance,
        // with no repeated first-return credit or normal animation.
        manager.refuse=retry;
        scene(2,retry ? 0 : 9);
        a._execute();
        sample(3); started=!retry; a._execute();
        if (retry) {
            CHECK(a.mWarpOrder==2 && logbook.orders==2);
            manager.refuse=false;
            scene(4,9);
            a._execute();
            sample(5); started=true; a._execute();
        }
        CHECK(manager.starts==1 && !a.mWarpOrder && !queue.mOrderCount);
        CHECK(animations==1 && logbook.changes==!boss);
    }
    // At z=499.8 the chord extends about 14.14 to either side of x=0.
    for (int variant=0;variant<5;++variant) {
        daWarphr_c a;
        reset(a,0x6b);
        for (int k=0;k<4;++k) {
            sample(k);
            move(vessel,{k<phase+2?-20.f:20.f,0,variant==1?500.f:499.8f});
            if (variant==2 && k==phase+2) vessel.old=vessel.current;
            if (variant==3) mounted=k>=phase+2;
            if (variant==4 && k==phase+2) ++vessel.mBsPcId;
            a._execute();
            CHECK(logbook.orders==int(k==3 && !variant));
            CHECK(logbook.changes==logbook.orders);
        }
    }
}
void portalCancel() {
    for (int v=0;v<11;++v) {
        daWarphr_c a;
        reset(a,0x6b);
        sample(0); move(vessel,{0,0,499.8f}); a._execute();
        CHECK(!queue.mOrderCount && !a.mWarpOrder);
        if (v==0) mounted=false;
        if (v==1) hasShip=false;
        if (v==2) logbook.busy=true;
        if (v==3) a.demoActorID=1;
        if (v==4) ++vessel.mBsPcId;
        if (v==5) ++player.mBsPcId;
        if (v==6) ++a.mBsPcId;
        if (v==7) ++vessel.current.roomNo;
        if (v==8) { sample(1); sample(2); }
        if (v==9) a.eventInfo.mCommand=dEvtCmd_INDEMO_e;
        if (v==10) entryGame.play.mNextStage.enable=1;
        sample(1); move(vessel,{20,0,499.8f}); a._execute();
        CHECK(!logbook.changes && !logbook.orders && !a.mWarpOrder);
        entryGame.play.mNextStage.enable=0;
        mounted=hasShip=true; logbook.busy=false; a.demoActorID=0; a.eventInfo={};
        sample(2); move(vessel,{21,0,499.8f}); a._execute();
        sample(3); move(vessel,{22,0,499.8f}); a._execute();
        CHECK(!queue.mOrderCount);
        sample(4); move(vessel,{0,0,499.8f}); a._execute();
        sample(5); move(vessel,{-20,0,499.8f}); a._execute();
        CHECK(logbook.orders==1 && logbook.changes==1);
    }
}

void pots(int phase) {
    for (bool potFirst : {true,false}) for (bool sustained : {true,false}) {
        daObj_Warpt_c a;
        reset(a,0x41);
        const int order=(potFirst && phase)?3:1;
        for (int k=0;k<=order;++k) {
            sample(k);
            bool touching=k==phase || (sustained && k>phase);
            move(player,{touching?29.f:31.f,0,0});
            if (potFirst) a._execute();
            if (touching) {
                ride_CB(&body,&a,&player);
                ride_CB(&body,&a,&player);
            }
            if (!potFirst) a._execute();
            CHECK(logbook.orders==int(k==order) && inits<=1);
            CHECK(!warps && !logbook.changes);
        }
        CHECK(inits==1 && animations==(order+1)/2);
        scene(order+1,11);
        a._execute();
        sample(order+2); a._execute();
        CHECK(manager.starts==1 && warps==1 && logbook.changes==1 && logbook.orders==1);
        CHECK(mesh.mUseFlags==0x100 && potLink.mNoResetFlg0==0x40000);
    }
}
void potRetry() {
    for (int phase : {0,1}) {
        daObj_Warpt_c a;
        reset(a,0x41);
        for (int k=0;k<=phase;++k) { sample(k); a._execute(); }
        ride_CB(&body,&a,&player);
        const int order=2*phase+1;
        move(player,{31,0,0});
        for (int k=phase+1;k<=order;++k) { sample(k); a._execute(); }
        CHECK(inits==1 && logbook.orders==1);
        l_HIO.mNoRide=true; // the event already owns retries and the cut
        manager.refuse=true;
        scene(order+1,0); a._execute();
        sample(order+2); a._execute();
        CHECK(logbook.orders==2 && inits==1 && !warps);
        manager.refuse=false;
        scene(order+3,11); a._execute();
        sample(order+4); a._execute();
        CHECK(manager.starts==1 && logbook.changes==1 && warps==1 && inits==1);
    }
}

void potCancel() {
    // A closing callback may precede execution or follow it. In the latter
    // case also invalidate at the intervening midpoint, then restore.
    for (int phase : {0,1}) for (bool potFirst : {false,true})
    for (int v=0;v<24;++v) {
        if (v>=22 && !(phase && potFirst)) continue;
        daObj_Warpt_c a;
        reset(a,0x41);
        sample(0);
        if (phase) { a._execute(); sample(1); }
        if (potFirst) a._execute();
        move(player,{v==0?30.f:0.f,v==1?20.f:0.f,0});
        if (v==2) flying=true;
        if (v==3) l_HIO.mNoRide=true;
        if (v==4) entryGame.play.mPlayerInfo[0].mpPlayer.p=&vessel;
        if (v==20) entryGame.play.mNextStage.enable=1;
        ride_CB(v==5?nullptr:&body,&a,v==6?&vessel:&player);
        entryGame.play.mNextStage.enable=0;
        if (!phase && !potFirst) a._execute();
        if (v==7) ++a.mBsPcId;
        if (v==8) ++player.mBsPcId;
        if (v==9) mesh.mUseFlags=0x100;
        if (v==10) ++mesh.mUseFlags;
        if (v==11) a.mCurMode=MODE_CLOSE;
        if (v==12) entryGame.play.mNextStage.enable=1;
        if (v==13) { sample(phase+1); sample(phase+2); }
        if (v==14) ++player.current.roomNo;
        if (v==15) entryGame.play.mEvtCtrl.mMode=2;
        if (v==16) l_HIO.mNoRide=true;
        if (v==17) entryGame.play.mpPlayerPtr[0].p=&vessel;
        if (v==18) ++a.current.roomNo;
        if (v==19) ++a.eventInfo.mCommand;
        if (v==21) a.mpBodyBgW2.value=nullptr;
        move(player,{33,0,0});
        if (phase && potFirst) {
            if (v==22) mesh.mUseFlags=0x100;
            sample(2); a._execute();
            if (v==22) mesh={};
            if (v==23) mesh.mUseFlags=0x100;
        }
        if (!phase || potFirst) sample(phase ? 3 : 1);
        a._execute();
        CHECK(!inits && !queue.mOrderCount && !warps && !logbook.orders);
        mesh={}; entryGame={}; flying=false; l_HIO={}; a.mCurMode=MODE_OPEN;
        a.eventInfo={}; a.mpBodyBgW2.value=&body;
        sample(2); move(player,{}); a._execute();
        sample(3); a._execute();
        CHECK(!inits && !queue.mOrderCount); // geometry alone cannot manufacture a ride
        sample(4); ride_CB(&body,&a,&player); a._execute();
        sample(5); a._execute();
        CHECK(inits==1 && queue.mOrderCount==1);
    }
}

void rateChecks() {
    // A midpoint-only encounter belongs to Hybrid. Legacy N=2/4 still
    // evaluates the closing point. N=1 must retain ordinary entry.
    for (int n : {1,2,4}) for (int actor=0;actor<3;++actor) {
        daObj_Warpt_c pot;
        daWarphr_c light;
        swc00_class sw;
        if (!actor) cylinder(sw);
        if (actor==1) reset(light,0x6b);
        if (actor==2) reset(pot,0x41);
        for (int k=0;k<n;++k) {
            sample(k,0,n);
            move(player,{k?140.f:0.f,0,0});
            move(vessel,{k?510.f:0.f,0,0});
            if (!actor) daSwc00_Execute(&sw);
            if (actor==1) light._execute();
            if (actor==2) {
                if (!k) ride_CB(&body,&pot,&player);
                pot._execute();
            }
            CHECK(deletes==int(!actor && n==1));
            CHECK(logbook.orders==int(actor && n==1));
        }
    }
    daObj_Warpt_c pot;
    daWarphr_c light;
    swc00_class sw;
    cylinder(sw);
    sample(0); move(player,{131,0,0}); move(vessel,{501,0,0});
    daSwc00_Execute(&sw); light._execute(); pot._execute();
    for (int i=0;i<3;++i) {
        sample(1,2); player.current.pos=vessel.current.pos={};
        daSwc00_Execute(&sw); light._execute(); ride_CB(&body,&pot,&player); pot._execute();
    }
    sample(1); player.current.pos={131,0,0}; vessel.current.pos={501,0,0};
    daSwc00_Execute(&sw); light._execute(); pot._execute();
    CHECK(!deletes && !logbook.orders && !inits && !logbook.changes && animations==2);
}
int checks() {
    CHECK(t60_converted(0x6b) && t60_converted(0x41) && t60_converted(0x12a));
    for (int phase : {0,1}) {
        switches(phase);
        portal(phase);
        pots(phase);
    }
    switchCancel();
    portalCancel();
    potRetry();
    potCancel();
    rateChecks();
    std::puts("PASS Hybrid entry switches, Hyrule light and warp pot in both phases");
    return 0;
}
}
