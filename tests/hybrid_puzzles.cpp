// FORK: host fixture for the puzzle execute paths and the real whole-step guard.
#include <cstdlib>
#include <unordered_map>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <type_traits>
#include <cstring>
#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr,"%s:%d frame %u: %s\n",__FILE__,__LINE__,frame,#expr); std::exit(1); \
} } while (0)
using u8 = uint8_t;
using s8 = int8_t;
using s16 = int16_t;
using u16 = uint16_t;
using s32 = int32_t;
using u32 = uint32_t;
using u64 = uint64_t;
using f32 = float;
using f64 = double;
using BOOL = int;
constexpr int TRUE = 1, FALSE = 0;
template<class T> using be = T;
template<class T> using gptr = T*;
struct cXyz {
    float x, y, z;
    cXyz operator-(cXyz b) const { return {x-b.x, y-b.y, z-b.z}; }
};
static u32 frame, mode, nextId = 10;
struct Place { cXyz pos{}; int roomNo = 4; struct { s16 y{}; } angle{}; };
struct fopAc_ac_c {
    u32 mBsPcId = ++nextId;
    int mProcName = 0xa8;
    u32 __vtbl = 0;
    cXyz scale{1,1,1};
    int mProfName = 0xa8;
    u32 mParameters = 0x0dff17ff;
    Place home, current, old;
    struct {
        bool accept = false;
        int mCommand = 0, mCondition = 0;
        bool checkCommandDemoAccrpt() { return accept || mCommand == 2; }
        void onCondition(int) {}
    } eventInfo;
} player, vessel;
static fopAc_ac_c* requester;

namespace gabi {
template<class T> struct Local { T v{}; T* get() { return &v; } T* operator->() { return &v; } T& operator*() { return v; } };
template<class F> struct ptmf;
template<class T> T load(u32);
template<> u32 load<u32>(u32);
template<class T> T* at(u32 a) {
    static u32 words[5]{}, id = 22;
    static float vy;
    if constexpr (std::is_same_v<T,u32>) {
        if (a == 0x101FF558) return &frame;
        if (a == 0x1004) return &id;
        if (a >= 0x1300 && a < 0x1314) return &words[(a-0x1300)/4];
    }
    if constexpr (std::is_same_v<T,float>) if (a == 0x1340) return &vy;
    if constexpr (std::is_same_v<T,float>) if (a == 0x1000) return &player.current.pos.x;
    if constexpr (std::is_same_v<T,cXyz>) if (a == 0x2314) return &player.current.pos;
    if constexpr (std::is_same_v<T,fopAc_ac_c>) {
        if (a == 0x4000) return &vessel;
        if (a == 0x2000) return &player;
        if (a == 0x1000) return requester;
        if (!a) return nullptr;
    }
    CHECK(false);
}
u32 ea(const void* a) { return !a ? 0 : a == &player ? 0x2000 : a == &vessel ? 0x4000 : 0x1000; }
u32 guest_addr(const char*) { return 17; }
float fadds_ppc(float a,float b) { return a+b; }
float fmuls_ppc(float a,float b) { return a*b; }
int ftoi(float a) { return int(a); }
}
#define GABI_GAME_BUILD 1
#include "d/actor/d_a_swtact_t60.h"
#include "d/actor/d_a_tag_event_t60.h"
float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" void wwhd_t60py_swap_begin() {}
extern "C" void wwhd_t60py_swap_end() {}
extern "C" void wwhd_t60_whole_picture(u32) {}
static std::unordered_map<u32,u32> latches;
extern "C" void wwhd_t60_latch_set(u32 k,u32 v) { latches[k]=v; }
extern "C" int wwhd_t60_latch_pending(u32 k,u32 v) {
    if (latches.contains(k) && latches[k]==v) return 1;
    latches.erase(k);
    return 0;
}
extern "C" int wwhd_t60_pic_on() { return 0; }
extern "C" void wwhd_t60_pic_record(u32,const void*,int,const float*,
    void (*)(u32,const void*,const float*,int), void (*)(u32,const void*,float*)) { CHECK(false); }

struct {
    bool ship, conducting, busy, on, hold, advance, done;
    int answer = -2, requests, reads, writes, resets, orders, sounds, changes, demos;
} logbook;
namespace Link08 { enum { daPyProc_TACT_WAIT_e = 1, daPyProc_TACT_PLAY_e }; }
struct daPy_lk_c {
    int mCurProc = Link08::daPyProc_TACT_WAIT_e, mProcVar6 = -1, mProcVar7 = -1;
    s32 getTactMusic();
} linkSong;
void sample(int k, unsigned owner = 1, int n = 2) {
    mode = owner;
    if (owner != 2) ++wwhd_t60_step_counter;
    wwhd_t60_steps = n;
    wwhd_t60_stepk = k % n + 1;
    wwhd_t60_first = wwhd_t60_stepk == 1;
    wwhd_t60_tick30 = wwhd_t60_stepk == unsigned(n);
    if (wwhd_t60_first && owner != 2) ++frame;
    t60_set_dt(t60_step_dt());
}
bool dComIfGp_event_runCheck() { return logbook.busy; }
void dComIfGs_onSwitch(int sw, int room) {
    CHECK(sw == 23 && room == 4);
    ++logbook.writes;
    logbook.on = true;
}
bool dComIfGs_isSwitch(int sw, int room) {
    CHECK((sw == 23 || sw == 24) && room == 4);
    return sw == 23 ? logbook.on : logbook.hold;
}
void dComIfGs_offSwitch(int sw, int room) {
    CHECK(sw == 23 && room == 4);
    ++logbook.resets;
    logbook.on = false;
}
int fopAcM_GetRoomNo(fopAc_ac_c* a) { return a->current.roomNo; }
struct daSwTact_c : fopAc_ac_c {
    u8 mAnswer{}, mTrigger{}, mPlayerStatus{}, mSwitchNo = 23;
    float getR() { return 50; }
    void set_mtx() {}
    s32 getAnswer();
    bool _execute();
};
enum { daPyStts0_SHIP_RIDE_e = 2, daPyStts1_WIND_WAKER_CONDUCT_e = 1 };
u32 checkPlayerStatus(int i, int flag) { return (i ? logbook.conducting : logbook.ship) ? flag : 0; }
fopAc_ac_c* dComIfGp_getPlayer(int) { return &player; }
float PSVECSquareMag(cXyz* v) { return v->x*v->x + v->y*v->y + v->z*v->z; }
float std_sqrtf(float f) { return std::sqrt(f); }
struct Virtuals { struct { u32 get() { return 0; } } setTactZev, getTactMusic; } virtuals;
Virtuals* getPlayerVirtuals(fopAc_ac_c*) { return &virtuals; }
namespace gabi {
void call_ptr(u32,fopAc_ac_c*,u32 id,s32 answer,u32) {
    CHECK(id == nextId);
    logbook.answer = answer;
    ++logbook.requests;
}
template<class T> T call_ptr(u32,fopAc_ac_c*) { ++logbook.reads; return linkSong.getTactMusic(); }
}

// Simulated collision Move replaces the hit at each registration.
struct Target {
    int registrations = 0;
    bool hit = false, alive = true;
    u32* source = nullptr;
    bool ChkTgHit() { return hit && alive; }
    void* GetTgHitObj() { return source; }
    void SetC(cXyz*) {}
};
void dComIfG_Ccsp_Set(Target* t) { ++t->registrations; t->hit = false; }
bool cCcD_Obj_ChkAtType(void* x, u32 mask) { return (*static_cast<u32*>(x) & mask) != 0; }
enum {
    AT_TYPE_SWORD=2, AT_TYPE_BOMB=32, AT_TYPE_BOOMERANG=64, AT_TYPE_BOKO_STICK=128,
    AT_TYPE_MACHETE=0x400, AT_TYPE_SKULL_HAMMER=0x10000, AT_TYPE_FIRE_ARROW=0x4000,
    AT_TYPE_ICE_ARROW=0x40000, AT_TYPE_LIGHT_ARROW=0x80000, AT_TYPE_NORMAL_ARROW=0x100000,
    AT_TYPE_STALFOS_MACE=0x1000000, AT_TYPE_DARKNUT_SWORD=0x4000000
};
struct daSwAt_c : fopAc_ac_c {
    Target mCyl;
    int mSwitchNo = 23, mAtType{};
    bool _execute();
};

enum { OFF_WAIT, TO_ON_READY, TO_ON_ORDER, TO_ON_DEMO, ON_WAIT, ON_TIMER };
enum { SWITCH_ON = 1, COLLISION_CYLINDER = 2 };
enum { TYPE_DIRECT, TYPE_EVENT_DELAY, TYPE_EXTERNAL_RESET, TYPE_EVENT_NOSOUND };
enum { JA_SE_SHOCK_SW_ON, JA_SE_OBJ_COL_SWC_NSTONE, dEvtCnd_UNK2_e };
struct daSwhit0_c : fopAc_ac_c {
    Target mColCyl, mColSph;
    struct Animation { int played = 0; void play() { ++played; } } mAnm, mTexAnm;
    int mState = OFF_WAIT, mOnTimer{}, mTimer{}, timer{}, type{}, flags = 2, mEventIdx = 9, mStaffId{};
    u8 mHitTimer{};
    int getType() { return type; }
    int getSwNo() { return 23; }
    int getSwNo2() { return 24; }
    int getTimer() { return timer; }
    int getEvNo() { return 13; }
    void onFlag(int f) { flags |= f; }
    void offFlag(int f) { flags &= ~f; }
    bool checkFlag(int f) { return flags & f; }
    int checkHit(), actionOffWait(), actionToOnReady(), actionToOnOrder(), actionToOnDemo(),
        actionOnWait(), actionOnTimer(), DemoProc();
};
void fopAcM_seStart(daSwhit0_c*,int sound,int) {
    if (sound == JA_SE_OBJ_COL_SWC_NSTONE) ++logbook.sounds;
    else ++logbook.changes;
}
#include "d/actor/d_a_swhit0_t60.h"
u8 swhitCalcTimer(u8* v) { return *v ? --*v : 0; }
void fopAcM_orderOtherEventId(daSwhit0_c*,int idx,int ev,int,int,int) {
    CHECK(idx == 9 && ev == 13); ++logbook.orders;
}
int dComIfGp_evmng_getMyStaffId(const char*,void*,int) { return 3; }
bool dComIfGp_evmng_endCheck(int) { return logbook.done; }
void dComIfGp_event_reset() {}
bool dComIfGp_evmng_getIsAddvance(int) { return logbook.advance; }
int dComIfGp_evmng_getMyActIdx(int,char**,int,int,int) { return 1; }
void dComIfGp_evmng_cutEnd(int) {}
u32 action_table[2];

struct daTag_Event_c : fopAc_ac_c {
    enum { ACTION_WAIT, ACTION_ARRIVAL, ACTION_HUNT, ACTION_HUNT2, ACTION_READY, ACTION_EVENT,
           ACTION_SPE_ARRIVAL, ACTION_SPE_HUNT, ACTION_SPE_READY, ACTION_SPE_EVENT,
           ACTION_MJ_HUNT, ACTION_MJ_READY };
    u8 mAction = ACTION_HUNT;
    int mEventIdx = 9, mHuntTimer{}, mBkType{};
    u32 mArrivalDelay{};
    cXyz scale{0.125f,0.125f,1};
    u8 getEventNo(), getSwbit();
    int cancelShutter() { return 0; }
    void actionArrival() { CHECK(false); }
    void actionSpeArrival() { CHECK(false); }
    int actionSpeReady();
    int actionMjReady();
    void actionSpeEvent() {}
    void actionEvent() {}
    void demoInitProc() { ++logbook.demos; }
    int huntBlocked(), actionHunt(), actionMjHunt(), actionSpeHunt(), actionReady(), actionHunt2();
};
struct Game {
    u32 mLinkPlayer = 0x2000, mPlayerStatus{};
    float mArrivalChange{};
    u16 mArrivalCount = 1;
} game;
Game* TagEvent_game(u32) { return &game; }
int daTag_getBk(int) { return 0; }
static bool queueFull;
static int (*enqueue)(daTag_Event_c*,int,u32);
int TagEvent_orderOtherEventId(daTag_Event_c* tag,int idx,u32 num,int,int,int) {
    CHECK(idx == 9 && (num == 13 || num == 255)); ++logbook.orders;
    if (enqueue) return enqueue(tag,idx,num);
    return !queueFull;
}
int TagEvent_getEventIdx(u32,u32,u32) { return 9; }
void TagEvent_subtract(cXyz* a,cXyz* out,cXyz* b) { *out = *a - *b; }
namespace TagEvent {
using gabi::Local;
u32 play() { return 4; }
void eventFlag() {}
void onEventBit(u32 bit) { CHECK(bit == 0x2740); ++logbook.changes; }
bool isSwitch(daTag_Event_c* a,int bit) { return dComIfGs_isSwitch(bit,a->current.roomNo); }
void onSwitch(daTag_Event_c* a,int bit) { dComIfGs_onSwitch(bit,a->current.roomNo); }
}
#include "puzzles.inc"
#include "hybrid_puzzles_contacts.h"
#include "hybrid_puzzles_entries.h"

static void crestChecks(int phase) {
    constexpr int songs[] = {0,1,5,2,3,4};
    for (int answer : {0,1,2,3,4,5,255}) {
        daSwTact_c a;
        a.mAnswer = answer;
        const int song = answer == 255 ? 3 : songs[answer];
        logbook = {};
        linkSong = {};
        linkSong.mProcVar7 = song;
        // Independent XZ reference. A grazing pass along z=49.9375 is
        // inside for 1.25 samples centered on the chosen physical update.
        for (int k = 0; k < 6; ++k) {
            sample(k);
            const double x = 4*(k-2-phase), z = 49.9375;
            player.current.pos = {float(x),100,float(z)};
            const bool inside = x*x + z*z <= 2500;
            const int before = logbook.reads;
            CHECK(a._execute());
            CHECK(logbook.reads-before == int(inside) && logbook.writes == int(k >= 2+phase));
            CHECK(t60::dt() == 0.5f);
        }
        player.current.pos = {30,100,40};
        logbook.ship = logbook.conducting = true;
        sample(6); a._execute();
        CHECK(!logbook.requests && logbook.reads == 1);
        logbook.ship = false;
        linkSong.mProcVar7 = answer == 255 ? 6 : (song+1)%6;
        sample(7); a._execute();
        CHECK(logbook.requests == 1 && logbook.answer == (answer == 255 ? -1 : song));
        CHECK(logbook.writes == 1);
        linkSong.mProcVar7 = song;
        logbook.busy = true;
        sample(8); a._execute();
        CHECK(a.mTrigger && logbook.writes == 1);
        linkSong.mCurProc = Link08::daPyProc_TACT_PLAY_e;
        linkSong.mProcVar6 = song;
        logbook.busy = false;
        sample(9,2); a._execute();
        CHECK(a.mTrigger && logbook.writes == 1);
        for (int k = 9; k < 17; ++k) {
            sample(k); a._execute();
            CHECK(!a.mTrigger && logbook.writes == 2 && logbook.requests == 1);
        }
        linkSong.mCurProc = 0;
        sample(17); a._execute();
        linkSong.mCurProc = Link08::daPyProc_TACT_WAIT_e;
        linkSong.mProcVar7 = song;
        sample(18); a._execute();
        CHECK(logbook.writes == 3);
        // A valid contact remains pending while busy even after exit.
        linkSong.mProcVar7 = -1;
        sample(19); a._execute();
        logbook.busy = true;
        linkSong.mProcVar7 = song;
        sample(20); a._execute();
        player.current.pos = {0,0,50.0625f};
        sample(21); a._execute();
        CHECK(a.mTrigger && logbook.writes == 3);
        logbook.busy = false;
        sample(22); a._execute();
        CHECK(!a.mTrigger && logbook.writes == 4);
        // Same location, slot, process number and song on a new instance.
        player.current.pos = {};
        sample(23); a._execute();
        CHECK(logbook.writes == 5);
        const auto reused = a.mBsPcId;
        a = {};
        a.mBsPcId = reused;
        a.mAnswer = answer;
        logbook.conducting = false;
        hybridPuzzle::reset<hybridPuzzle::Performance>(&a);
        sample(24); a._execute();
        CHECK(logbook.writes == 6);
    }
}

static void tags(int phase) {
    using Tag = daTag_Event_c;
    auto move = [](Tag& a,int k,cXyz p) {
        sample(k);
        player.old = player.current;
        player.current.pos = p;
        CHECK(daTag_Event_Execute(&a));
    };
    // At speed 8/sample, z=12.375 puts the chord through a 12.5
    // cylinder for only 0.44 samples. The tangent z=12.5 is excluded.
    for (int action : {Tag::ACTION_HUNT,Tag::ACTION_MJ_HUNT,Tag::ACTION_SPE_HUNT}) {
        for (int variant = 0; variant < 9; ++variant) {
            logbook = {}; game = {};
            Tag a;
            hybridPuzzle::reset<hybridPuzzle::Hunt>(&a);
            a.mAction = action;
            const float z = variant == 1 ? 12.5f : 12.375f;
            const float y = variant == 2 ? 12.51f : 12.5f;
            CHECK(std::hypot(4.0,z) > 12.5);
            if (variant == 3) game.mArrivalCount = 0;
            if (variant == 4) game.mLinkPlayer = 0;
            move(a,1+phase,{-4,y,z});
            CHECK(!logbook.orders);
            game = {};
            if (variant == 5) ++player.mBsPcId;
            if (variant == 6) ++a.mBsPcId;
            if (variant == 7) player.current.pos.x = -8; // placement reset
            if (variant == 8) ++player.current.roomNo;
            move(a,2+phase,{4,y,z});
            CHECK(logbook.orders == int(variant == 0));
            if (variant == 0) {
                CHECK(a.mAction == (action == Tag::ACTION_HUNT ? Tag::ACTION_READY :
                    action == Tag::ACTION_MJ_HUNT ? Tag::ACTION_MJ_READY : Tag::ACTION_SPE_READY));
                if (!phase) {
                    move(a,3,{12,y,z});
                    CHECK(logbook.orders == 1);
                }
            }
        }
    }
    // Queue refused a real crossing. Leave before the next dispatch.
    // A newly available slot must receive the retry unless cancelled.
    for (bool cancel : {false,true}) {
        logbook = {}; game = {};
        Tag a;
        hybridPuzzle::reset<hybridPuzzle::Hunt>(&a);
        move(a,1+phase,{-4,0,12.375f});
        queueFull = true;
        move(a,2+phase,{4,0,12.375f});
        CHECK(a.mAction == Tag::ACTION_READY && logbook.orders == 1);
        queueFull = false;
        logbook.on = cancel;
        for (int k = 3+phase; k <= (phase ? 5 : 3); ++k) move(a,k,{30,0,0});
        CHECK(logbook.orders == (cancel ? 1 : 2));
        CHECK(!logbook.demos && !logbook.writes);
        a.eventInfo.accept = !cancel;
        move(a,phase ? 7 : 5,{30,0,0});
        CHECK(logbook.demos == !cancel && logbook.writes == !cancel);
    }
    for (bool cancel : {false,true}) {
        logbook = {};
        Tag a;
        move(a,1+phase,{-4,0,12.375f});
        move(a,2+phase,{4,0,12.375f});
        CHECK(a.mAction == Tag::ACTION_READY && logbook.orders == 1);
        a.eventInfo.accept = !cancel;
        logbook.on = cancel;
        for (int k = 3+phase; k <= 7; ++k) {
            move(a,k,{30,0,0});
            const int due = k >= (phase ? 5 : 3) && !cancel;
            CHECK(logbook.orders == 1 && logbook.writes == due && logbook.demos == due);
        }
        CHECK(a.mAction == (cancel ? Tag::ACTION_WAIT : Tag::ACTION_EVENT));
    }
    logbook = {};
    Tag a;
    a.mArrivalDelay = u32(-2);
    for (int k = 0; k < 4; ++k) {
        move(a,k,{0,0,0});
        CHECK(!logbook.orders && a.mArrivalDelay == u32(-2+(k+1)/2));
    }
    move(a,4,{0,0,0});
    CHECK(logbook.orders == 1);
    a = Tag{}; logbook = {};
    a.mAction = Tag::ACTION_HUNT2;
    a.mHuntTimer = 2;
    for (int k = 0; k < 6; ++k) {
        move(a,k,{0,0,0});
        CHECK(logbook.orders == int(k == 5));
    }
    // Height is valid at only one end of each diagonal. At x=0
    // the first is above the slab; the second descends through it.
    CHECK(!hybridPuzzle::crosses(-40,0,0,40,40,0,100,10));
    CHECK(hybridPuzzle::crosses(-40,20,0,40,0,0,100,10));
    CHECK(!hybridPuzzle::crosses(-40,NAN,0,40,0,0,100,10));
}

static void strikes(int phase) {
    // A brief projectile crossing, followed by a reset and re-entry.
    // Use the actual attack masks (including the two throw-only masks
    // rejected by type 0). Each reader polls on the next execute.
    for (u32 attack : {0x40u,0x80u,0x400u,0x4000u,0x40000u,0x80000u,0x100000u,
                       0x1000000u,0x4000000u,0x10000000u,0x20000000u}) {
        for (int type : {0,2,4}) {
            const bool eligible = type==0 ? (attack & 0x5000480u) :
                                  type==2 ? attack==0x40 : (attack & 0x1c4000u);
            logbook = {};
            daSwAt_c sw;
            sw.mAtType = type;
            for (int k=0;k<phase+7;++k) {
                if (k==phase+3) logbook.on=false;
                sample(k);
                sw._execute();
                CHECK(logbook.writes==int(eligible)*(int(k>phase)+int(k>phase+4)));
                sw.mCyl.source=&attack;
                sw.mCyl.hit=k==phase || k==phase+4;
            }
        }
    }
    constexpr u32 valid[] = {2,32,64,0x10000,0x40000,0x8000,0x800};
    for (int type = 0; type <= 6; ++type) {
        for (int variant = 0; variant < 5; ++variant) {
            daSwAt_c a;
            logbook = {};
            a.mAtType = type == 6 ? 255 : type;
            u32 attack = variant == 1 ? 8 : valid[type];
            const bool match = !variant || (variant == 1 && type == 6);
            for (int k = 0; k < 7; ++k) {
                sample(k);
                a._execute();
                CHECK(a.mCyl.registrations == k+1);
                CHECK(logbook.writes == int(match && k > phase));
                // Collision at phase only. A displaced or deleted source
                // before the read must not satisfy the filter.
                const int x = 10*(k-phase);
                a.mCyl.hit = x*x < 25 && variant != 4;
                a.mCyl.source = variant == 2 ? nullptr : &attack;
                a.mCyl.alive = variant != 3;
            }
        }
    }
    daSwAt_c a;
    logbook = {};
    u32 attack = 2;
    for (int k = 0; k < 8; ++k) {
        sample(k);
        if (k == 5) logbook.on = false;
        a._execute();
        a.mCyl.hit = k != 4;
        a.mCyl.source = &attack;
        CHECK(logbook.writes == int(k >= 1)+int(k >= 6));
    }
}

static void crystals(int phase) {
    // Execute reads the collision from the preceding Move. Timings below
    // are relative to that first response, in physical half-frames.
    const int start = phase+1;
    logbook = {};
    daSwhit0_c a;
    a.timer = 1;
    for (int k = 0; k <= start+38; ++k) {
        const int elapsed = k-start;
        sample(k);
        daSwhit0_Execute(&a);
        CHECK(a.mColSph.registrations == k+1);
        CHECK(a.mColCyl.registrations == (k+1)/2);
        CHECK(a.mAnm.played == (k+1)/2 && a.mTexAnm.played == (k+1)/2);
        CHECK(logbook.writes == int(elapsed >= 0) + int(elapsed >= 37));
        CHECK(logbook.sounds == int(elapsed >= 0)+int(elapsed >= 16)+int(elapsed >= 37));
        // ON_WAIT loads 15 one stock tick later. Fifteen decrements,
        // then the zero check at elapsed 2*(1+15+1).
        CHECK(logbook.resets == int(elapsed >= 34));
        CHECK(logbook.on == ((elapsed >= 0 && elapsed < 34) || elapsed >= 37));
        a.mColSph.hit = k == phase || elapsed == 14 || elapsed == 15 || elapsed == 36;
    }
    for (int type : {TYPE_EVENT_DELAY,TYPE_EVENT_NOSOUND}) {
        logbook = {};
        a = {};
        a.type = type;
        const int deadline = type == TYPE_EVENT_DELAY ? 14 : 0;
        for (int k = 0; k <= start+deadline+8; ++k) {
            const int elapsed = k-start;
            sample(k);
            logbook.busy = elapsed == 2 && type == TYPE_EVENT_DELAY;
            a.eventInfo.accept = elapsed >= deadline+2;
            logbook.advance = elapsed == deadline+2;
            logbook.done = elapsed >= deadline+6;
            daSwhit0_Execute(&a);
            a.mColSph.hit = k == phase;
            CHECK(logbook.orders == int(elapsed >= deadline));
            CHECK(logbook.writes == int(elapsed >= deadline+2));
            CHECK(logbook.changes == logbook.writes && logbook.sounds == int(elapsed >= 0));
        }
        CHECK(a.mState == ON_WAIT);
    }
    // External reset and a strike just after cooldown on the other half.
    // A second strike one sample too soon must still be rejected.
    logbook = {};
    a = {};
    a.type = TYPE_EXTERNAL_RESET;
    for (int k = 0; k <= start+33; ++k) {
        const int elapsed = k-start;
        sample(k);
        if (elapsed == 4) logbook.on = false;
        daSwhit0_Execute(&a);
        a.mColSph.hit = k == phase || elapsed == 16 || elapsed == 31 || elapsed == 32;
        CHECK(logbook.writes == int(elapsed >= 0)+int(elapsed >= 17));
        CHECK(logbook.sounds == logbook.writes+int(elapsed >= 33));
    }
}

static void controls() {
    for (int n : {1,2,4}) {
        logbook = {};
        daSwTact_c crest;
        daSwAt_c sw;
        daSwhit0_c crystal;
        daTag_Event_c tag;
        player.current.pos = {};
        linkSong.mProcVar7 = 0;
        for (int k = 0; k < n; ++k) {
            sample(k,0,n);
            crest._execute();
            sw._execute();
            daSwhit0_Execute(&crystal);
            daTag_Event_Execute(&tag);
            const int due = k+1 == n;
            CHECK(logbook.writes == due && sw.mCyl.registrations == due);
            CHECK(crystal.mColSph.registrations == due && crystal.mAnm.played == due);
            CHECK(tag.mAction == (due ? tag.ACTION_WAIT : tag.ACTION_HUNT));
        }
    }
}
int main(int argc, char** argv) {
    if (argc == 2 && !std::strcmp(argv[1],"entries")) return entries::checks();
    if (argc == 2 && std::strcmp(argv[1],"actors")) return contactChecks(argv[1]);
    for (int phase : {0,1}) {
        crestChecks(phase);
        tags(phase);
        strikes(phase);
        crystals(phase);
    }
    controls();
    std::puts("PASS Hybrid puzzle actors: crest, tags, strike filters, crystal cooldown, expiry and events");
}
