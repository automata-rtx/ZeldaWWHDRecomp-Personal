// FORK: standalone, no game code or assets. Build with empty true60.h and
// d/t60_whole.h in build/lifts before decomp/wwhd_src/include on the include path.
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <map>
#include <utility>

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
int main() {
    assert(normalPath(0, 0, 255, 1));
    assert(!normalPath(1, 0, 255, 1) && !normalPath(2, 0, 255, 1));
    assert(!normalPath(0, 1, 255, 1) && !normalPath(0, 0, 4, 1) && !normalPath(0, 0, 255, 255));
    Actor a;
    mem[104] = 17;
    mem[100 + 0xB4] = 0x1002A048;
    assert(!stepping(100));
    float mesh = 0, rider = 10;
    for (int i = 0; i < 150; ++i) {
        ++frame;
        n = i < 75 ? 2 : i % 3 == 0 ? 4 : 3;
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
            assert(next != mesh);
            rider += next - mesh;
            mesh = next;
            assert(std::fabs(rider - mesh - 10) < .001f);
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
    assert(run(a, liftEnd(0, 0, 500, 0, true), 1.25f));
    assert(a.current.pos.y == .15f && a.current.pos.vibration == .625f);
    assert(a.current.pos.x == 4 && a.current.pos.z == -3);
    assert(liftEnd(500, 0, 500, 0, false) == 500.f - .3f);
    assert(liftEnd(50, 0, 500, 3, true) == 60);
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
    mem[100 + 0xB4] = 0;
    marks[stepKey(100)] = a.mBsPcId;
    assert(!stepping(100) && !stepping(0));
    std::puts("hybrid lift checks passed");
}
