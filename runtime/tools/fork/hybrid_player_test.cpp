// FORK: offline only. From the repository root:
// clang++ -std=c++20 -ffp-contract=off -Idecomp/wwhd_src/include -Idecomp/tools/verify/include runtime/tools/fork/hybrid_player_test.cpp -o build/hybrid_player_test.exe
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <initializer_list>

using u32 = uint32_t;
using u64 = uint64_t;
using s32 = int32_t;
using s16 = int16_t;
using f32 = float;
template<class T> using be = T;
struct cXyz { float x, y, z; };
struct esa_class { struct { cXyz pos; } current; };

// t60c::heldInt needs only a frame counter and distinct guest addresses.
namespace gabi {
u32 frame;
template<class T> T* at(u32 address) {
    assert(address == 0x101FF558);
    return &frame;
}
u32 ea(const void* actor) { return *static_cast<const u32*>(actor); }
template<class T> struct ptmf;
float fmuls_ppc(float a, float b) { return a * b; }
}

#define GABI_GAME_BUILD 1
#include "d/actor/d_a_player_hybrid.h"
#include "d/actor/d_a_player_posadd_t60.h"
#include "d/actor/d_a_projectile_hybrid.h"
#include "d/actor/d_a_esa_t60.h"

float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
static unsigned mode;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }

static void pass(unsigned m, u32 n, u32 k) {
    mode = m;
    wwhd_t60_steps = n;
    wwhd_t60_stepk = k;
    wwhd_t60_dt = 1.f / n;
    wwhd_t60_first = k == 1;
    wwhd_t60_tick30 = k == n;
    if (m != 2) {
        ++wwhd_t60_step_counter;
        if (k == 1) ++gabi::frame;
    }
}

static void linkArc(float initial, float g, float cap, bool heavy) {
    hybridLink::Flight flight{};
    float p[3] = {190000.f, 5000.f, -319256.f};
    float y = p[1], speed = initial, ref = initial;
    float apex = y, expectedApex = y;
    const float limit = heavy ? cap * 1.5f : cap;
    for (int frame = 0; frame < 100; ++frame) {
        const float prev = ref;
        ref = heavy ? float(double(g) * 2.25 + ref) : ref + g;
        if (ref < limit) ref = limit;
        if (prev > 0 && ref <= 0) expectedApex = y;
        y += ref;
        const float startX = p[0], startZ = p[2];
        for (int k : {1, 2}) {
            pass(1, 2, k);
            const float old = speed;
            speed += g * (heavy ? 2.25f : 1.f) * .5f;
            if (speed < limit) speed = limit;
            float base = p[1];
            double dy = speed * .5f + (speed - old) * .25f;
            assert(flight.advance(p, p[1], old, g, cap, heavy, speed, dy, base) == (k == 2));
            if (old > 0 && speed <= 0) apex = base;
            // Exercise the actual compensated add, including an XZ ramp
            // and a separate collision push rounded after the own move.
            const double whole[3] = {k == 1 ? 1.5 : 3.011, 0., -5.1};
            const double part[3] = {whole[0] * .5, dy, whole[2] * .5};
            float out[3];
            lkT60_posAdd(p, part, whole, out);
            const float push[3] = {.125f, 0.f, -.25f};
            assert(lkT60_posAddCc(out, push, p));
            if (k == 1) {
                pass(2, 2, 1); // output-only pass has no actor execute
                assert(!hybridLink::split());
            }
        }
        assert(p[1] == y && speed == ref && apex == expectedApex);
        assert(p[0] == (startX + 3.011f) + .25f);
        assert(p[2] == (startZ - 5.1f) - .5f);
    }
}

static void interruptions() {
    hybridLink::Flight flight{};
    int players[2];
    for (int change = 0; change < 7; ++change) {
        pass(1, 2, 1);
        float v = -175.f, base = 1000.f;
        double dy = -87.75;
        flight.advance(players, base, -174.f, -2.5f, -175.f, false, v, dy, base);
        pass(1, 2, 2);
        if (change == 6) ++wwhd_t60_step_counter;
        dy = -87.5;
        assert(!flight.advance(players + (change == 0), change == 1 ? 912.f : 912.25f,
                               change == 2 ? 5.f : v, change == 3 ? -3.f : -2.5f,
                               change == 4 ? -20.f : -175.f, change == 5, v, dy, base));
        assert(dy == -87.5 && base == 1000.f);
    }
}

static int crossing(unsigned m, float speed, float gravity, float threshold) {
    for (int i = 1; i <= 32; ++i) {
        pass(m, 2, (i & 1) ? 1 : 2);
        if (hybridLink::battleThreshold(speed < threshold)) return i;
        speed += gravity * .5f;
    }
    return 0;
}

static void combat() {
    // procBtRollCut: frame 10 starts at 4, then crosses the strict <4
    // threshold halfway to frame 11. The low-target jump also crosses early.
    assert(crossing(0, 40.f, -4.f, 4.f) == 20);
    assert(crossing(1, 40.f, -4.f, 4.f) == 21);
    const float lowJump = 5.f * __builtin_sqrtf(2.f * 30.f / 5.f);
    assert(crossing(0, lowJump, -5.f, 5.f) == 6);
    assert(crossing(1, lowJump, -5.f, 5.f) == 7);
    // These ordinary launches already cross on the original frame.
    for (unsigned m : {0u, 1u}) {
        assert(crossing(m, 32.5f, -3.75f, 3.75f) == 17);
        assert(crossing(m, 70.f, -9.f, 18.f) == 13);
        assert(crossing(m, 29.f, -5.f, 5.f) == 11);
    }
    pass(1, 2, 2);
    wwhd_t60_dt = 1.f; // held Link executes once at frame end
    assert(hybridLink::battleThreshold(true));
    assert(!hybridLink::battleThreshold(false));
}

static void projectiles() {
    u32 bait = 0x100, rock = 0x200;
    cXyz p{319256.f, 200.f, -190000.f}, q = p;
    cXyz v{10.02f, 19.f, -3.011f}, w{-37.02f, 0.f, 15.011f};
    auto move = [](u32& actor, cXyz& pos, cXyz vel, float push = 0.f) {
        const cXyz before = pos;
        pos.x += t60c::step(vel.x) + push;
        pos.z += t60c::step(vel.z);
        hybridProjectile::finish(&actor, before.x, before.z, pos, vel);
    };
    assert((p.x + v.x * .5f) + v.x * .5f != p.x + v.x);
    for (int frame = 0; frame < 40; ++frame) {
        if (frame == 20) { w.x = -w.x; w.z = -w.z; } // reflected rock
        const cXyz a = p, b = q;
        const float sy = v.y;
        for (int k : {1, 2}) {
            pass(1, 2, k);
            move(bait, p, v);
            p.y += esa60_fall(v.y, 3.f);
            v.y -= t60c::step(3.f);
            move(rock, q, w);
            if (k == 1) assert(p.x == a.x + v.x * .5f && q.z == b.z + w.z * .5f);
        }
        assert(p.x == a.x + v.x && p.z == a.z + v.z && p.y == a.y + sy);
        assert(q.x == b.x + w.x && q.z == b.z + w.z);
    }
    for (int change = 0; change < 5; ++change) {
        pass(1, 2, 1);
        if (change != 0) move(bait, p, v, change == 1 ? 4.f : 0.f);
        if (change == 2) p.x += 20.f; // wall correction
        if (change == 3) v.x = -v.x;
        pass(1, 2, 2);
        const float x = p.x, push = change == 4 ? 4.f : 0.f;
        move(bait, p, v, push);
        assert(p.x == x + (v.x * .5f + push));
    }
    for (u32 n : {1u, 2u, 3u, 4u}) for (u32 k = 1; k <= n; ++k) {
        pass(0, n, k);
        assert(!hybridLink::split() && hybridLink::battleThreshold(true));
        const float x = p.x;
        move(bait, p, v);
        assert(p.x == x + t60c::step(v.x));
    }
}

int main() {
    wwhd_t60_step_counter = UINT32_MAX - 1;
    linkArc(19.f, -3.f, -175.f, false);
    linkArc(27.f, -3.f, -175.f, false);
    linkArc(16.8f, -2.4f, -175.f, false);
    linkArc(19.f, -3.f, -175.f, true);
    linkArc(-174.f, -2.5f, -175.f, false);
    interruptions();
    combat();
    projectiles();
    std::puts("hybrid_player_test passed");
}
