// FORK: minimal host inputs and observable service calls for gameplay.inc.
// No guest layout or allocation. Unexpected guest memory reads fail closed.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <type_traits>
#include <vector>

using u8 = uint8_t;
using s16 = int16_t;
using s32 = int32_t;
using u32 = uint32_t;
using f32 = float;
using f64 = double;
using BOOL = int;
constexpr BOOL TRUE = 1, FALSE = 0;
template<class T> using be = T;
struct cXyz {
    float x, y, z;
    cXyz operator-(cXyz b) const { return {x-b.x, y-b.y, z-b.z}; }
};
struct fopAc_ac_c { struct { cXyz pos; } current{}; u32 mBsPcId = 1; } player;

u32 l_frameCounter, substep, steps;
u32 physicalSample() { return (l_frameCounter - 1) * steps + substep; }
#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "%s:%d frame %u step %u/%u: %s\n", __FILE__, __LINE__, \
                 l_frameCounter, substep, steps, #expr); std::exit(1); \
} } while (0)

namespace gabi {
template<class T> struct Local {
    T data{};
    T* get() { return &data; }
    T& operator*() { return data; }
    T* operator->() { return &data; }
};
template<class T> T* at(u32 address) {
    static u32 old[5], id = 17;
    static float vy;
    if constexpr (std::is_same_v<T, u32>) {
        if (address == 0x101FF558) return &l_frameCounter;
        if (address == 0x1004) return &id;
        if (address >= 0x1300 && address < 0x1314) return &old[(address - 0x1300)/4];
    }
    if constexpr (std::is_same_v<T, float>) if (address == 0x1340) return &vy;
    CHECK(false);
}
u32 ea(const void*) { return 0x1000; }
template<class T> T load(u32);
template<class T, class... Args> T call(u32, Args...);
float fadds_ppc(float a, float b) { return a+b; }
s32 ftoi(float v) { return s32(v); }
}

#define GABI_GAME_BUILD 1
#include "d/actor/d_a_player_t60.h"
#include "d/actor/d_a_swtact_t60.h"
float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
int wwhd_t60_test_convert, wwhd_t60_test_unconvert;
extern "C" int wwhd_t60_test_converted(int) { return 0; }
extern "C" int wwhd_t60_test_unconverted(int) { return 0; }
extern "C" void wwhd_t60py_swap_begin() {}
extern "C" void wwhd_t60py_swap_end() {}
extern "C" void wwhd_t60_latch_set(u32, u32) {} // no riders on the crest
extern "C" int wwhd_t60_pic_on() { return 0; }
extern "C" void wwhd_t60_pic_record(u32, const void*, int, const float*,
    void (*)(u32,const void*,const float*,int), void (*)(u32,const void*,float*)) { CHECK(false); }

// Wind Crest virtual calls and event system.
struct {
    bool ship, conducting, event;
    int song = -1, answer = -2, requests, reads, writes;
} crest;
extern "C" void wwhd_t60_whole_picture(u32) {}
struct daSwTact_c : fopAc_ac_c {
    u8 mAnswer{}, mTrigger{}, mPlayerStatus{}, mSwitchNo = 23;
    u32 mBsPcId = 17;
    struct { int roomNo = 4; } home;
    float getR() { return 50; }
    void set_mtx() {}
    s32 getAnswer();
    bool _execute();
};
enum { daPyStts0_SHIP_RIDE_e = 2, daPyStts1_WIND_WAKER_CONDUCT_e = 1 };
u32 checkPlayerStatus(int i, int flag) { return (i ? crest.conducting : crest.ship) ? flag : 0; }
fopAc_ac_c* dComIfGp_getPlayer(int) { return &player; }
float PSVECSquareMag(cXyz* v) { return v->x*v->x + v->y*v->y + v->z*v->z; }
float std_sqrtf(float f) { return std::sqrt(f); }
bool dComIfGp_event_runCheck() { return crest.event; }
void dComIfGs_onSwitch(int id, int room) {
    CHECK(id == 23 && room == 4);
    ++crest.writes;
}
struct Virtuals { struct { u32 get() { return 0; } } setTactZev, getTactMusic; } virtuals;
Virtuals* getPlayerVirtuals(fopAc_ac_c*) { return &virtuals; }
namespace gabi {
void call_ptr(u32, fopAc_ac_c*, u32 id, s32 answer, u32) {
    CHECK(id == 17);
    crest.answer = answer;
    ++crest.requests;
}
template<class T> T call_ptr(u32, fopAc_ac_c*) { ++crest.reads; return crest.song; }
}

// Synthetic tuning and a single scripted random sample per decision.
#include "d/actor/d_a_bk_hybrid.h"
extern "C" int wwhd_t60_latch_pending(u32, u32) { return 0; } // expiry tested in hybrid_enemies
enum { ACTION_FIGHT = 1, ACTION_JYUNKAI = 2 };
struct tn_class {
    u32 mBsPcId = 2;
    struct { int mAction, mMode; } mDamageReaction{3, 3};
    float mPlayerDistance = 200, mPlayerHeightDistance = 0;
    int mHasWepon = 1;
    s16 mCountDownTimers[4]{};
};
struct { float mFightRange = 400, mAttackRange = 200, mAttackChance = 30; int mAttackCheckDelay = 8; } l_tnHIO;
struct { int rolls, paths, waits; bool charge; float sample; } combat;
int tn_checkCutCharge(fopAc_ac_c*) { return combat.charge; }
void path_check(tn_class*) { ++combat.paths; }
void wait_set(tn_class*) { ++combat.waits; }
float REG_F(int,int) { return 0; }
float cM_rndF(float max) { CHECK(max == 100); ++combat.rolls; return combat.sample; }
