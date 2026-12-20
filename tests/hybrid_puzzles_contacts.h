// Engine boundaries for the real order, checkStart, demoCheck, ride and trap executes.
#include "d/actor/d_a_obj_trap_t60.h"
int wwhd_t60_test_convert, wwhd_t60_test_unconvert;
extern "C" int wwhd_t60_test_converted(int) { return 0; }
extern "C" int wwhd_t60_test_unconverted(int) { return 0; }
static bool held, later;
static cXyz playerStart;
extern "C" int wwhd_t60_held(unsigned id) { return held && id==player.mBsPcId; }
extern "C" int wwhd_t60_fs_read(u32,int what,void* out) {
    CHECK(what==3 || what==1);
    if (held || (what==3)==later) return 0;
    *static_cast<cXyz*>(out)=playerStart;
    return 1;
}

enum { dEvtType_TALK_e, dEvtType_DOOR_e, dEvtType_OTHER_e, dEvtType_COMPULSORY_e,
       dEvtType_POTENTIAL_e, dEvtType_ITEM_e, dEvtType_SHOWITEM_X_e, dEvtType_SHOWITEM_Y_e,
       dEvtType_SHOWITEM_Z_e, dEvtType_SHOWITEM_HD_e, dEvtType_CATCH_e, dEvtType_TREASURE_e,
       dEvtType_PHOTO_e, dEvtType_CHANGE_e };
enum { dEvtCmd_INDEMO_e = 2, dEvtCnd_CANTALK_e = 1, dEvtMode_NONE_e = 0, dEvtMode_TALK_e = 1, dEvtMode_DEMO_e = 2, dEvtMode_COMPULSORY_e = 3 };
struct EventOrder {
    u16 mEventType, mFlag, mHindFlag;
    u32 mActor1, mActor2;
    s16 mEventId;
    u16 mPriority;
    s8 mNextOrderIdx;
    u8 mEventInfoIdx;
};
struct EventControl {
    EventOrder slots[8]{};
    u8 mFirstOrderIdx{}, mOrderCount{}, mMode{}, mEventEndSound{};
    u16 mEventFlag{};
    u8 field_0xdb{}, field_0xdc{}, mbEndProc{};
    u32 accepted{};
    s32 order(u32,u32,u32,u32,u32,u32,u32);
    BOOL checkStart(), demoCheck(u32), beforeFlagProc(u32), checkChange(), check();
    int ended{};
    u8 field_0xde{}, mEventInfoIdx{}, mTalkButton{}, mbInPhoto{}, mItemNo{};
    BOOL endProc();
    void talkEnd() { CHECK(false); }
    void demoEnd() {
        CHECK(mMode==dEvtMode_DEMO_e && requester);
        requester->eventInfo.mCommand=player.eventInfo.mCommand=0;
        ++ended;
    }
    void changeProc() { CHECK(false); }
    void soundProc() {}
    void setParam(u32 o) { accepted = o; }
    void afterFlagProc(u32) {}
    bool talkCheck(u32) { CHECK(false); }
    bool doorCheck(u32) { CHECK(false); }
    BOOL potentialCheck(u32);
    bool itemCheck(u32) { CHECK(false); }
    bool talkXyCheck(u32) { CHECK(false); }
    bool photoCheckOrder(u32) { CHECK(false); }
    bool catchCheck(u32) { CHECK(false); }
} queue;
struct GameState { struct { int mItemNowLife = 4, mVibration{}; } play; } state;
void eventStopQuake(u32,int) {}
GameState* play() { return &state; }
struct Manager {
    int starts{}, id{};
    bool refuse{};
    bool order(u32 next) { if (refuse) return false; ++starts; id = next; return true; }
    int getEventEndSound(u32) { return 0; }
} manager;
Manager* evmng() { return &manager; }
void eventStartSound(int) { CHECK(false); }
void JUT_ASSERT_fail(const char*,int,const char*) { CHECK(false); }
fopAc_ac_c* fopAcM_SearchByID(u32 id) {
    return requester && requester->mBsPcId == id ? requester : nullptr;
}
namespace gabi {
struct Cpu { u32 r[32]; } machine, *cpu = &machine;
u8 info;
template<> u8 load<u8>(u32 a) { CHECK(a==11); return info; }
template<> EventOrder* at<EventOrder>(u32 a) {
    CHECK(a>=0x1000 && a<0x10c0 && (a-0x1000)%24==0);
    return &queue.slots[(a-0x1000)/24];
}
float fmadds(float a,float b,float c) { return std::fma(a,b,c); }
}

namespace daObjMagmarock {
struct Act_c : fopAc_ac_c {
    int mTimer = 30, mTiltAngle{}, mRiderFrames{}, mHasRider{}, mStartStay = 1;
    float mRiderQuat[4]{};
    int proc = 1;
    int mElapsedFrames{}, mBrkFrame{}, mBckFrame{};
    void* mpBackground{};
    void stay_proc_init(), stay_proc(), quake_proc_init();
};
}
using daObjMagmarock_c = daObjMagmarock::Act_c;
static daObjMagmarock_c* slab;
struct MagmarockPlay { int mBgS; } magma;
u32 magmaGetPlay() { return 0x3000; }
void* ptr(u32) { return nullptr; }
void magmaBgRegister(int*,void*,daObjMagmarock_c*) {}
namespace gabi {
template<> MagmarockPlay* at<MagmarockPlay>(u32) { return &magma; }
template<> daObjMagmarock_c* at<daObjMagmarock_c>(u32) { return slab; }
}
enum { MAGMAROCK_STAY = 1, MAGMAROCK_QUAKE };
void process(u32, int proc) { slab->proc=proc; }
bool isProcess(u32, int proc) { return slab->proc==proc; }
void sound(u32, int id, u32) { CHECK(id==0x380f); ++logbook.sounds; }
void magmaVectorDifference(cXyz* a,void* out,cXyz* b) { auto d=*a-*b; std::memcpy(out,&d,12); }
void magmaVectorCross(void* a,void* out,void*) {
    cXyz d; std::memcpy(&d,a,12);
    cXyz v{-d.z,0,d.x}; std::memcpy(out,&v,12);
}
float magmaVectorSquareMag(void* a) { cXyz v; std::memcpy(&v,a,12); return PSVECSquareMag(&v); }
float magmaSqrt(float f) { return std::sqrt(f); }
bool magmaVectorNormalize(void* a) { return magmaVectorSquareMag(a)>1.e-6f; }
void magmaAddCalcAngle(int*,int,int,int) { ++logbook.changes; }
struct { struct { float mSin{}, mCos=1; } mEntries[65536]; } l_sincos;

#include "hybrid_puzzles_trap.h"

namespace shutter {
struct Link { u32 mParameters=0xffff6000; int mInitState=2; } link;
Link* btdPlayer(u32 p) { CHECK(p==0x2000); return &link; }
u32 dComIfGp_ea() { return 0x70000; }
constexpr u32 actorEvent_OTHER=dEvtType_OTHER_e, actorEvent_POTENTIAL=dEvtType_POTENTIAL_e;
u32 player() { return 0x2000; }
u32 actMngGuest_dEvmng_getEventPrio(u32 managerAddr, u32 id) {
    CHECK(managerAddr==0x752c4 && id==42);
    return 0; // BS_SHUTTER_START
}
s32 actMngGuest_dEvt_order(u32 controller, u32 kind, u32 priority, u32 flags,
                          u32 hind, u32 actor, u32 linkAddr, u32 id, u32 info) {
    CHECK(controller==0x751d0 && priority==255);
    ::gabi::info=u8(info);
    return queue.order(kind,priority,flags,hind,actor,linkAddr,id);
}
u32 exception;
namespace gabi {
template<class T> T load(u32 addr) { CHECK(addr==0x70000+0x52c4+0x24 && sizeof(T)==4); return exception; }
}
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wunused-variable"
#include "contacts.inc"
#pragma clang diagnostic pop

// The spawn is already outside Gohma's trigger. The stage shutter has
// priority zero in the resource, which resolves to the same 255 as the
// potential order. Test both arrival orders and the next scene check.
static void shutterCases(int phase) {
    for (bool guarded : {false,true}) for (bool bossFirst : {true,false}) {
        fopAc_ac_c boss{};
        requester=&boss;
        queue={}; manager={}; player.eventInfo={};
        sample(phase);
        shutter::exception=207;
        auto intro=[&] {
            if (!guarded || !shutter::gohmaShutterPending(0x2000))
                CHECK(shutter::fopAcM_orderPotentialEvent(0x1000,2,65535,0));
        };
        auto door=[] { CHECK(shutter::fopAcM_orderOtherEventIdRegister(0,42,255,65535,0,1)); };
        if (bossFirst) intro();
        door();
        if (!bossFirst) intro();
        queue.check();
        CHECK(queue.mMode==dEvtMode_DEMO_e && queue.mOrderCount==0);
        if (!guarded && bossFirst) {
            CHECK(!manager.starts && boss.eventInfo.mCommand==2 && !player.eventInfo.mCommand);
            // WAIT_START retries on the very check that releases Gohma.
            // No idle update is available to clear Link's original demo.
            door();
            queue.mEventFlag|=8;
            queue.check();
            CHECK(queue.ended==1 && queue.mMode==dEvtMode_DEMO_e);
        }
        CHECK(manager.starts==1 && manager.id==42 && player.eventInfo.mCommand==2);
        CHECK(!boss.eventInfo.mCommand);
        if (guarded) {
            intro();
            CHECK(!queue.mOrderCount);
            shutter::exception=~0u;
            queue.mEventFlag|=8;
            queue.check();
            CHECK(queue.mMode==dEvtMode_NONE_e && !player.eventInfo.mCommand);
            sample(phase+2);
            intro();
            queue.check();
            CHECK(queue.mMode==dEvtMode_DEMO_e && boss.eventInfo.mCommand==2);
            CHECK(!player.eventInfo.mCommand && manager.starts==1);
        }
        requester=nullptr;
    }
}
static void queueCases(int phase) {
    shutterCases(phase);
    using T=daTag_Event_c;
    enqueue=[](T*,int id,u32 num) {
        gabi::info=u8(num);
        return queue.order(dEvtType_OTHER_e,10,1,65535,0x1000,0x2000,id);
    };
    for (int path : {T::ACTION_HUNT,T::ACTION_MJ_HUNT,T::ACTION_SPE_HUNT}) for (int variant=0;variant<7;++variant) {
        const bool special=path==T::ACTION_SPE_HUNT;
        T tag;
        tag.mProfName=0x199;
        tag.mAction=path;
        requester=&tag;
        queue={}; logbook={}; manager={}; player.eventInfo={};
        if (variant==4) tag.mParameters=0x0d23ff04; // disable byte is 0xff, gate byte is 0x23
        player.current.pos={};
        sample(phase);
        daTag_Event_Execute(&tag);
        CHECK(queue.mOrderCount==1 && !manager.starts);
        // The scene already ran on this pair's first step. Only a valid
        // request may become INDEMO on the following scene execute.
        if (variant==1) logbook.on=true;
        if (!phase) { sample(1); daTag_Event_Execute(&tag); }
        if (variant==2 || variant==4) logbook.on=true;
        if (variant==3) ++tag.mBsPcId;
        if (variant==5) manager.refuse=true;
        bool cancelled=variant==3 || (!special && (variant==1 || variant==2));
        if (cancelled) CHECK(queue.order(dEvtType_OTHER_e,12,1,65535,0,0x2000,42));
        sample(2);
        t60_set_dt(1.f);
        queue.check();
        CHECK(queue.mMode==(variant==5?dEvtMode_NONE_e:dEvtMode_DEMO_e));
        CHECK(manager.id==(cancelled?42:variant==5?0:9));
        CHECK(tag.eventInfo.checkCommandDemoAccrpt()==(!cancelled && variant!=5));
        CHECK(!queue.mOrderCount);
        t60_set_dt(.5f);
        if (variant==3) continue;
        if (variant==6) logbook.on=true; // acceptance wins over later cancellation
        daTag_Event_Execute(&tag);
        CHECK(!logbook.demos);
        sample(3); daTag_Event_Execute(&tag);
        if (variant==5) {
            CHECK(queue.mOrderCount==1 && !logbook.demos);
            sample(4); manager.refuse=false; queue.check(); CHECK(queue.mMode==dEvtMode_DEMO_e);
            sample(5); daTag_Event_Execute(&tag);
        }
        CHECK(logbook.demos==!cancelled && logbook.writes==int(!cancelled && variant!=4 && !special));
        CHECK(logbook.changes==int(special));
        CHECK(tag.mAction==(cancelled?T::ACTION_WAIT:special?T::ACTION_SPE_EVENT:T::ACTION_EVENT));
    }
    // A second midpoint request must not erase the first stamp. Even a
    // full queue acknowledges a repeat, while refusing a distinct ninth.
    requester=nullptr;
    queue={}; manager={};
    auto order=[](int id,int priority) { return queue.order(dEvtType_OTHER_e,priority,1,65535,0,0x2000,id); };
    sample(0);
    CHECK(order(10,10) && order(11,11));
    sample(1);
    CHECK(order(10,10) && queue.mOrderCount==2);
    for (int id=12;id<=17;++id) CHECK(order(id,id==17?2:id));
    CHECK(queue.mOrderCount==8 && order(11,11) && !order(18,3));
    CHECK(queue.checkStart() && manager.id==17 && manager.starts==1);
    enqueue=nullptr;
}
static void slabCases(int phase) {
    for (int variant=0; variant<5; ++variant) {
        daObjMagmarock_c a;
        slab=&a;
        a.mParameters=0x01000000 | (phase?2:255);
        a.stay_proc_init();
        const int duration=phase?60:30;
        CHECK(a.mTimer==duration);
        if (variant==3) a.proc=0;
        logbook={};
        auto ride=[&] {
            daObjMagmarock_ride_call_back(nullptr,&a,reinterpret_cast<u8*>(&player));
        };
        player.current.pos={variant==2?0.f:50.f,0,0};
        sample(phase,2); ride();
        CHECK(!a.mHasRider && !logbook.changes);
        for (int k=0;k<2*duration+4;++k) {
            sample(k);
            if (k==phase || (variant==1 && k>phase && k<6)) ride();
            if (variant==4 && k==phase) ride();
            CHECK(t60::dt()==.5f);
            if (variant==3) {
                CHECK(a.mHasRider==int(phase && k>=phase));
                if (k>=phase) break;
                continue;
            }
            const bool contact=variant!=2;
            CHECK(a.mHasRider==int(contact && k>=phase));
            if (t60::tick30() && a.proc==MAGMAROCK_STAY) a.stay_proc();
            CHECK(logbook.sounds==int(contact && k>=2*duration+1));
            if (k<2*duration+1) CHECK(a.mTimer==duration-(contact?(k+1)/2:0));
            CHECK(a.mRiderFrames==int(contact && k%2 && (k==phase || (variant==1 && k<6))));
            a.mRiderFrames=0;
        }
    }
}
#include "hybrid_puzzles_trap_cases.h"
static void rateControls() {
    for (int n : {1,2,4}) {
        daObjTrap_c trap;
        daObjMagmarock_c rock;
        slab=&rock;
        logbook={};
        player.old.pos=player.current.pos={26,0,399.75f};
        for (int k=0;k<n;++k) {
            sample(k,0,n);
            trap._execute();
            daObjMagmarock_ride_call_back(nullptr,&rock,reinterpret_cast<u8*>(&player));
            CHECK(rock.mHasRider==int(k+1==n));
            CHECK(trap.mMode==trap.MODE_MOVE && trap.current.pos.x==(k+1==n?50:0));
        }
    }
    // A real closing order from a legacy or single-step frame must not
    // inherit a pending Hybrid tag in the same queue slot.
    for (unsigned owner : {0u,1u}) {
        daTag_Event_c a;
        a.mProfName=0x199;
        requester=&a; queue={}; manager={}; logbook={};
        sample(0,owner,1);
        CHECK(queue.order(dEvtType_OTHER_e,10,1,65535,0x1000,0x2000,9));
        logbook.on=true;
        CHECK(queue.checkStart() && manager.id==9);
    }
}
static int contactChecks(const char* which) {
    CHECK(t60_converted(0x199) && t60_converted(0x2a) && t60_converted(0x87) && t60_converted(0xa8));
    rateControls();
    for (int phase : {0,1}) {
        if (!std::strcmp(which,"queue")) queueCases(phase);
        else if (!std::strcmp(which,"slab")) slabCases(phase);
        else if (!std::strcmp(which,"trap")) trapCases(phase);
        else CHECK(false);
    }
    std::printf("PASS Hybrid puzzles %s both phases\n",which);
    return 0;
}
