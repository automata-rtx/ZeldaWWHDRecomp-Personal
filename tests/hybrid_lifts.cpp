// FORK: run hybrid_lifts.ps1 for the isolated actor functions and stub headers.
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <map>
#include <utility>
#include "hybrid_reference.h"

// Console diagnostics, including on Windows hosts with GUI assertion dialogs.
#define assert(condition) do { if (!(condition)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #condition); std::exit(1); } } while (0)

using u32 = unsigned;
#define GABI_GAME_BUILD 1
#define GABI_T60 1
static unsigned mode = 1, frame, k, n, held;
static int swaps;
static float dt;
static std::map<unsigned, unsigned> mem, marks;
namespace t60 {
float dt() { return ::dt; }
bool first_step() { return k == 1; }
unsigned step() { return k; }
bool tick30() { return k == n; }
}
namespace t60w { unsigned frameTag() { return frame; } }
namespace gabi {
template<class T> unsigned ea(T* a) { return a->address; }
template<class T> T load(unsigned key) { return mem.at(key); }
}
float t60_set_dt(float v) { return std::exchange(dt, v); }
void t60py_swap_begin() { ++swaps; }
void t60py_swap_end() { --swaps; }
bool t60_held(unsigned id) { return held == id; }
void wwhd_t60_latch_set(unsigned key, unsigned id) { marks[key] = id; }
bool wwhd_t60_latch_pending(unsigned key, unsigned id) {
    if (marks.count(key) && marks.at(key) == id) return true;
    marks.erase(key);
    return false;
}
#include "d/actor/fork_lift.h"
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
static unsigned passengers;
extern "C" unsigned wwhd_fork_passengers(unsigned, unsigned) { return passengers; }
using namespace fork60::lift;

struct Mesh {
    unsigned address = 500, m_id = 2;
    Mesh* get() { return this; }
    Mesh* operator->() { return this; }
};
struct Actor {
    unsigned address = 100, mBsPcId = 17;
    Mesh mpBgW;
    struct { Pose pos{}; } current, old;
};
static bool run(Actor& a, float end, float vibration = 0.f) {
    Step lift(true);
    assert(dt == 1 && swaps == int(t60::tick30()));
    float offset = a.current.pos.vibration;
    bool early = lift.advance(&a, offset, [&](Pose& p) {
        p.y = end;
        p.x += 8;
        p.z -= 6;
        p.vibration = vibration;
    }, &offset);
    a.current.pos.vibration = offset;
    return early;
}

// Uninterrupted travel only. No lag, vibration, events or stop callbacks.
using s16=short; using s32=int; using f32=float;
template<class T> using be=T;
template<class T> using gptr=T*;
namespace gabi {
template<class T> void store(u32 key,T value) { mem[key]=value; }
int ftoi(float v) { return int(v); }
}
namespace t60objw { template<class T> struct Logic { static constexpr int kOps=0; }; }
namespace t60w {
template<class T> struct Guard {
    bool skip=false, model=false;
    Guard(T*,int) { assert(dt==1 && t60::tick30()); }
};
}
#define T60_STEP(step) assert(dt==1)
constexpr float zeroValueHD=0;
float fadds_ppc(float a,float b) { return a+b; }
float fsubs_ppc(float a,float b) { return a-b; }
float fmuls_ppc(float a,float b) { return a*b; }
float t60ArriveSlack(float) { assert(dt==1); return 0; }
namespace daObjHlift {
constexpr int TRUE=1, JA_SE_OBJ_PRT_LIFT_STOP=1;
struct Mtx34 { float y; } M_tmp_mtx;
struct { int mValue; } M_lift_move_flag;
struct Act_c : Actor {
    enum { Mode_L_U, Mode_U_L, Mode_DEMOREQ } mMode;
    struct { Pose pos{}; } home;
    Pose eyePos{};
    struct { s16 y; } shape_angle{};
    Mtx34 mBgMtx{};
    s16 mVibTimer=0, mVibAngle=0, mTimeLag=0;
    float mVibOffsetY=0, mMoveSpeed=0;
    void mode_l_u(); void mode_u_l(); void rot_set();
    s32 Execute(gptr<Mtx34>*);
    struct { void (Act_c::*mProc[2])()={&Act_c::mode_l_u,&Act_c::mode_u_l}; } mode_proc;
    void vib_set() { std::abort(); }
    void vib_proc() { assert(!mVibTimer); }
    void mode_upper_init() { std::abort(); }
    void mode_lower_init() { std::abort(); }
    void chk_demo_end() {}
    void se_whole() {}
    void set_mtx() { M_tmp_mtx.y=current.pos.y+mVibOffsetY; }
};
float distance(Act_c*) { return 500; }
void sound(Act_c*,int) { std::abort(); }
#include "hlift.inc"
}

// mode_l_u / mode_u_l chase speed first, then position. Away from
// either clamp the stock second difference is the signed speed change.
// Check the base height only, independently of the vibration offset.
static int rampErrors(bool up, bool braking) {
    using namespace daObjHlift;
    Act_c a;
    a.mBsPcId=mem.at(a.address+4);
    a.mMode=up ? Act_c::Mode_L_U : Act_c::Mode_U_L;
    Mtx34* mesh=nullptr;
    const float start = braking ? (up ? 450.f : 49.f) : (up ? 0.f : 500.f);
    const float v = braking ? 10.f : 0.f;
    const float dv = braking ? -1.2f : .3f;
    a.current.pos = {0,start,0,0};
    float speed = a.mMoveSpeed = v;
    int errors = 0;
    for (int i = 0; i < 3; ++i) {
        ++frame;
        const float y = a.current.pos.y;
        const float end = liftEnd(y, 0, 500, speed, up);
        speed += dv;
        assert(end == (up ? y + speed : y - speed));
        k = 1;
        assert(a.Execute(&mesh) && mesh && mesh->y==a.current.pos.y && !swaps && dt==.5f);
        const double t = i + .5;
        const double expected = start + (up ? 1 : -1) * (v*t + dv*t*(t+1)/2);
        // Three float additions at |y| <= 500 plus speed and sample
        // rounding. One ULP in the highest binade is 2^-15.
        if (!(std::abs(a.current.pos.y - expected) <= 4 * 0x1p-15)) {
            std::fprintf(stderr, "Hlift %s %s t=%.1f: y=%.7f expected %.7f (stock end %.7f)\n",
                         up ? "up" : "down", braking ? "brake" : "start", t,
                         a.current.pos.y, expected, end);
            ++errors;
        }
        k = 2;
        assert(a.Execute(&mesh) && mesh && mesh->y==end && !swaps && dt==.5f);
        assert(a.current.pos.y==end && a.old.pos.y==y && a.mMoveSpeed==speed);
    }
    return errors;
}
int main() {
    assert(normalPath(0, 0, 255, 1));
    assert(!normalPath(1, 0, 255, 1) && !normalPath(2, 0, 255, 1));
    assert(!normalPath(0, 1, 255, 1) && !normalPath(0, 0, 4, 1) && !normalPath(0, 0, 255, 255));
    Actor a;
    mem[104] = 17;
    mem[100 + 0xB4] = 0x1002A048;
    assert(!stepping(100));
    constexpr double interval = 1 / hybridReference::designHz;
    float mesh = 0, rider = 10;
    n = 2;
    for (int i = 0; i < 150; ++i) {
        ++frame;
        dt = 1.f / n;
        const float start = mesh, end = floorEnd(start, 0, 10, i < 75);
        for (k = 1; k <= n; ++k) {
            bool early = run(a, end);
            assert(early == (k != n) && dt == 1.f / n && !swaps);
            if (!early) {
                assert(a.current.pos.y == start && a.old.pos.y == start);
                a.current.pos.y = end;
            }
            const float next = a.current.pos.y;
            const double seconds = (i % 75 + double(k) / n) * interval;
            const double expected = i < 75 ? hybridReference::linear(0,10,seconds) :
                                            hybridReference::linear(750,-10,seconds);
            assert(std::abs(next - expected) < 1e-10); // integer heights, double time conversion
            rider += next - mesh;
            mesh = next;
            assert(rider == mesh + 10);
            assert(stepping(100));
            mode = 2;
            assert(!fork60::step() && !Step(true).split);
            mode = 1;
        }
        if (i == 74) assert(mesh == 750);
    }
    assert(mesh == 0 && floorEnd(745, 0, 10, true) == 750 && floorEnd(3, 0, 10, false) == 0);
    held = 17;
    assert(!stepping(100));
    held = 0;
    mode = 0;
    assert(!stepping(100) && !Step(true).split);
    mode = 1;
    dt = 1;
    assert(!Step(true).split);
    dt = .5f;
    assert(!Step(false).split);
    n = 2;
    k = 1;
    ++frame;
    const float firstRise = liftEnd(0, 0, 500, 0, true);
    assert(run(a, firstRise, 1.25f));
    assert(firstRise == .3f && a.current.pos.vibration == .625f);
    assert(a.current.pos.x == 4 && a.current.pos.z == -3);
    assert(liftEnd(50, 0, 500, 3, true) == 60);
    assert(liftEnd(50, 0, 500, 3, true, .5f) == 55);
    assert(liftEnd(499, 0, 500, 2, true, .5f) == 500);
    assert(liftEnd(.5f, 0, 500, 2, false, .5f) == 0);
    assert(liftEnd(500, 0, 500, 0, false) == 500.f - .3f);
    assert(liftEnd(450, 0, 500, 10, true) == 458.8f);
    assert(liftEnd(499, 0, 500, 2, true) == 500 && liftEnd(1, 0, 500, 2, false) == 0);
    // Same address and BG slot, different process. No inherited motion.
    mem[104] = a.mBsPcId = 18;
    a.current.pos.y = 42;
    k = 2;
    assert(!stepping(100) && !run(a, 70) && a.current.pos.y == 42);
    assert(!swaps && dt == .5f);
    for (unsigned vtable : {0x1002A7C4u, 0x100114F0u}) {
        mem[104] = ++a.mBsPcId;
        mem[100 + 0xB4] = vtable;
        ++frame;
        k = 1;
        assert(run(a, 52));
        assert(stepping(100));
        k = 2;
        assert(!run(a, 52));
        assert(a.current.pos.y == 42);
        dt = 1.f;
        Step fallback(true);
        assert(!fallback.advance(&a, 0, [](Pose&) { std::abort(); }));
        assert(!stepping(100));
        dt = .5f;
    }
    // FORK: a 30 Hz passenger, then one remaining hold on Link, then free.
    for (unsigned state : {fork60::passengers::Mixed, fork60::passengers::PlayerHeld}) {
        passengers = state;
        ++frame;
        for (k=1;k<=2;++k) {
            Step fallback(true);
            assert(!fallback.advance(&a, 0, [](Pose&) { std::abort(); }));
            assert(!fallback.split && dt==.5f && !swaps);
            assert(stepping(100)==(state==fork60::passengers::PlayerHeld));
        }
    }
    passengers=0;
    held=72; // Link is on another carrier. This lift must still step.
    ++frame; k=1;
    assert(run(a,52) && a.current.pos.y==47);
    k=2;
    assert(!run(a,52) && a.current.pos.y==42);
    held=0;
    int errors = 0;
    for (bool up : {false,true})
        for (bool braking : {false,true})
            errors += rampErrors(up, braking);
    mem[100 + 0xB4] = 0;
    marks[stepKey(100)] = a.mBsPcId;
    assert(!stepping(100) && !stepping(0));
    if (errors) return 1;
    std::puts("Hybrid lift fixtures passed");
}
