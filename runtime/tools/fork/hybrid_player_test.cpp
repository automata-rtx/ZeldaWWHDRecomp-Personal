// FORK: offline only. From the repository root:
// clang++ -std=c++20 -ffp-contract=off -Idecomp/wwhd_src/include -Idecomp/tools/verify/include runtime/tools/fork/hybrid_player_test.cpp -o build/hybrid_player_test.exe
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <numbers>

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
// Unused targeting dependencies of the player counter helpers.
template<class T> struct Local { T* get(); };
template<class T, class... Args> T call(u32, Args...);
float fmuls_ppc(float a, float b) { return a * b; }
}

#define GABI_GAME_BUILD 1
#include "d/actor/d_a_player_hybrid.h"
#include "d/actor/d_a_player_t60.h"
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

// Time in stock ticks. Keep an independent float state at tick boundaries:
// the game rounds speed, then adds that speed once to the world coordinate.
// Between anchors use the semi-implicit polynomial. When the first half
// clamps, its arc uses only the available change in speed. The whole tick
// still travels at the clamped end speed, even if only the second half clamps.
struct Motion {
    float y, v;

    Motion semiImplicit(double g, float cap, double t) const {
        const float speed = std::max(cap, float(v + g * t));
        if (t == 1.) return {y + speed, speed};
        // posMoveFromFootPos stores both speed and displacement as f32.
        // Quantize at those two boundaries before adding to the coordinate.
        const double effective = (double(speed) - v) / t;
        const float displacement = float(v * t + effective * t * (t + 1) / 2);
        return {y + displacement, speed};
    }

    // daEsa_Execute moves before subtracting gravity (explicit Euler).
    Motion baitSample(double t) const {
        return {float(y + v * t - 3 * t * (t - 1) / 2), float(v - 3 * t)};
    }

    bool matches(float height, float speed) const {
        return std::isfinite(height) && std::isfinite(speed) && height == y && speed == v;
    }
};

// Exercise Flight with the half-step inputs from posMoveFromFootPos.
static bool linkStep(hybridLink::Flight& flight, float p[3], float& speed,
                     float g, float cap, bool heavy, float& base) {
    const float old = speed;
    speed = std::max(cap * (heavy ? 1.5f : 1.f),
                     old + g * (heavy ? 2.25f : 1.f) * .5f);
    double dy = speed * .5f + (speed - old) * .25f;
    base = p[1];
    const bool resumed = flight.advance(p, p[1], old, g, cap, heavy, speed, dy, base);
    const double whole[3] = {3.011f, 0., -5.1f};
    const double part[3] = {whole[0] * .5, dy, whole[2] * .5};
    float out[3];
    lkT60_posAdd(p, part, whole, out);
    const float push[3] = {.125f, 0.f, -.25f};
    assert(lkT60_posAddCc(out, push, p));
    return resumed;
}

static void linkArc(float initial, float g, float cap, bool heavy) {
    hybridLink::Flight flight{};
    float p[3] = {190000.f, 5000.f, -319256.f};
    float speed = initial;
    Motion start{5000.f, initial};
    const double gravity = g * (heavy ? 2.25 : 1.);
    const float limit = cap * (heavy ? 1.5f : 1.f);
    for (int frame = 0; frame < 99; ++frame) {
        const float startX = p[0], startZ = p[2];
        for (int k : {1, 2}) {
            pass(1, 2, k);
            const float old = speed;
            float base;
            const bool resumed = linkStep(flight, p, speed, g, cap, heavy, base);
            assert(resumed == (k == 2));
            if (old > 0 && speed <= 0) assert(base == start.y);
            const double t = k * .5;
            assert(p[0] == float(startX + t * (3.011f + .25)));
            assert(p[2] == float(startZ + t * (-5.1f - .5)));
            const Motion expected = start.semiImplicit(gravity, limit, t);
            if (!expected.matches(p[1], speed))
                std::fprintf(stderr, "launch %g, tick %d, half %d: y %.10g vs %.10g, v %.10g vs %.10g\n",
                             initial, frame, k, p[1], expected.y, speed, expected.v);
            assert(expected.matches(p[1], speed));
            if (k == 1) {
                pass(2, 2, 1); // output-only pass has no actor execute
                assert(!hybridLink::split() && !hybridProjectile::split());
            } else {
                start = expected;
            }
        }
    }
}

static void adverseControls() {
    const Motion jump{0, 19};
    const Motion mid = jump.semiImplicit(-3, -175, .5);
    assert(mid.matches(8.375f, 17.5f));
    assert(!mid.matches(9.125f, 17.5f)); // raw continuous gravity
    assert(!mid.matches(8.f, 17.5f)); // chord between endpoints
    assert(!mid.matches(8.375f, 16.f)); // premature full update
    assert(!jump.semiImplicit(-3, -175, 1).matches(16.75f, 16.f)); // two Euler halves
    assert(!jump.baitSample(.5).matches(9.125f, 17.5f));
    assert(!jump.baitSample(1).matches(17.5f, 16.f));
    const Motion capped{1000, -174};
    assert(capped.semiImplicit(-2.5, -175, .5).matches(912.25f, -175.f));
    assert(!capped.semiImplicit(-2.5, -175, 1).matches(824.75f, -175.f)); // extra quarter-unit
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
        const float y = change == 1 ? 912.f : 912.25f;
        const float old = change == 2 ? 5.f : v;
        base = y;
        v = change == 2 ? 3.75f : -175.f;
        dy = change == 2 ? 1.5625 : -87.5;
        const double move = dy;
        const float speed = v;
        assert(!flight.advance(players + (change == 0), y, old, change == 3 ? -3.f : -2.5f,
                               change == 4 ? -20.f : -175.f, change == 5, v, dy, base));
        assert(dy == move && base == y && v == speed);
    }
}

// Synthetic floor sweep and launch. Both contact phases must retain the
// snap and the subsequent motion. A floor below the segment does nothing.
static void floorContact(float floor, int hitStep) {
    hybridLink::Flight flight{};
    float p[3] = {0, 1000, 0}, speed = -4;
    int hits = 0;
    for (int step = 1; step <= 4; ++step) {
        const int k = step % 2 ? 1 : 2;
        pass(1, 2, k);
        const float before = p[1];
        float base;
        const bool resumed = linkStep(flight, p, speed, -4, -175, false, base);
        assert(resumed == (k == 2 && step - 1 != hitStep));
        // Validate the approach before snapping can hide an error.
        const Motion origin = hits ? Motion{floor, 8} : Motion{1000, -4};
        const double elapsed = .5 * (step - (hits ? hitStep : 0));
        const double y = origin.y + origin.v * elapsed - 2 * elapsed * (elapsed + 1);
        assert(p[1] == y && speed == origin.v - 4 * elapsed);
        if (before > floor && p[1] <= floor) {
            assert(step == hitStep);
            ++hits;
            p[1] = floor;
            speed = 8;
        }
    }
    assert(hits == (hitStep != 0));
}

static void crossing(float initial, float gravity, float threshold, int decisionTick) {
    // procBtJump and procBtVerticalJump read the preceding tick's speed
    // before movement. A strict comparison at equality waits another tick.
    assert(initial + double(gravity) * decisionTick < threshold);
    assert(decisionTick == 0 || initial + double(gravity) * (decisionTick - 1) >= threshold);
    hybridLink::Flight flight{};
    float p[3]{}, speed = initial;
    int count = 0;
    for (int step = 0; step <= 2 * decisionTick; ++step) {
        pass(1, 2, step % 2 + 1);
        if (lkT60_countStep()) ++count;
        assert(count == step / 2 + 1);
        const bool transition = hybridLink::battleThreshold(speed < threshold);
        assert(transition == (step == 2 * decisionTick));
        if (transition) return;
        float base;
        linkStep(flight, p, speed, gravity, -175, false, base);
    }
    assert(false && "speed threshold missed");
}

static void combat() {
    crossing(40.f, -4.f, 4.f, 10);
    crossing(5.f * std::sqrt(2.f * 30.f / 5.f), -5.f, 5.f, 3);
    crossing(32.5f, -3.75f, 3.75f, 8);
    crossing(70.f, -9.f, 18.f, 6);
    crossing(29.f, -5.f, 5.f, 5);
    crossing(4.f, -4.f, 4.f, 1);
    crossing(std::nextafter(4.f, 0.f), -4.f, 4.f, 0);

    // A launch cancels a midpoint crossing before the decision. Only the
    // next sustained crossing qualifies (pre-move speeds 5, 3, 6, 4, 2).
    hybridLink::Flight flight{};
    float p[3]{}, speed = 5;
    for (int step = 0; step <= 4; ++step) {
        pass(1, 2, step % 2 + 1);
        assert(hybridLink::battleThreshold(speed < 4) == (step == 4));
        if (step == 1) speed = 8;
        float base;
        if (step < 4) linkStep(flight, p, speed, -4, -175, false, base);
    }

    // The last counted tick still owns both halves. A stale zero latch
    // must not extend that branch into the next tick.
    for (int duration : {0, 1, 7}) {
        int remaining = duration;
        for (int step = 0; step < 2 * (duration + 1); ++step) {
            pass(1, 2, step % 2 + 1);
            const bool counting = lkT60_countBranch(42, 0, remaining);
            assert(counting == (step < duration * 2));
            if (counting) lkT60_countDown(42, 0, remaining);
            assert(remaining == std::max(0, duration - 1 - step / 2));
        }
    }
    pass(1, 2, 2);
    wwhd_t60_dt = 1.f; // held Link executes once at frame end
    assert(hybridLink::battleThreshold(true));
    assert(!hybridLink::battleThreshold(false));
}

struct Projectile {
    u32 address; // first field for gabi::ea
    struct { cXyz pos; } current;
    cXyz speed;
    float gravity = -5, maxFallSpeed = -70;
    struct { cXyz m_cc_move{}; } mStts{};
};

static void baitStep(Projectile& bait) {
    float& y = bait.current.pos.y;
    const float start = y, v = bait.speed.y;
    y += esa60_fall(v, 3.f);
    bait.speed.y -= t60c::step(3.f);
    hybridProjectile::baitHeight(&bait, start, v);
}

static void baitContacts() {
    for (int change = 0; change < 3; ++change) {
        Projectile bait{0x100, {{0, 100, 0}}, {0, -4, 0}};
        pass(1, 2, 1);
        baitStep(bait);
        float& y = bait.current.pos.y;
        assert(y == 98.375f && bait.speed.y == -5.5f);
        // Cross the edge of a ledge at 99. Its 3 units of clearance
        // are local to the surface. A later impulse or carry is real.
        y = 99 + 3;
        hybridProjectile::baitContact(&bait);
        if (change == 1) y += 2;
        if (change == 2) bait.speed.y = 8;
        pass(1, 2, 2);
        baitStep(bait);
        assert(y == (change == 0 ? 96.f : change == 1 ? 101.625f : 106.375f));
        assert(bait.speed.y == (change == 2 ? 6.5f : -7.f));
    }
}

static void dropStep(Projectile& rock) {
    float& y = rock.current.pos.y;
    float& v = rock.speed.y;
    const float oldY = y, oldV = v;
    // Stub posMoveF's gravity, arc and external push before dropHeight.
    v = std::max(rock.maxFallSpeed, oldV + t60c::step(rock.gravity));
    y += t60c::step(v);
    y += .25f * (v - oldV);
    y += t60c::step(rock.mStts.m_cc_move.y);
    hybridProjectile::dropHeight(&rock, oldY, oldV);
}

static void fallingRocks() {
    for (float launch : {0.f, -66.f, -69.f, -70.f}) {
        Projectile rock{0x300, {{0, 5000, 0}}, {0, launch, 0}};
        Motion start{5000, launch};
        for (int frame = 0; frame < 16; ++frame) {
            for (int k : {1, 2}) {
                pass(1, 2, k);
                dropStep(rock);
                const Motion expected = start.semiImplicit(-5, -70, k * .5);
                assert(expected.matches(rock.current.pos.y, rock.speed.y));
                if (k == 2) start = expected;
            }
        }
    }
    // During a cap transition a new push must survive reconciliation.
    Projectile rock{0x300, {{0, 100, 0}}, {0, -66, 0}};
    pass(1, 2, 1);
    dropStep(rock);
    assert(rock.current.pos.y == 65.125f && rock.speed.y == -68.5f);
    pass(1, 2, 2);
    rock.mStts.m_cc_move.y = 4;
    dropStep(rock);
    assert(rock.current.pos.y == 31.75f && rock.speed.y == -70);
}

static void projectiles() {
    Projectile bait{0x100, {{319256.f, 200.f, -190000.f}}, {10.02f, 19.f, -3.011f}};
    cXyz& p = bait.current.pos;
    cXyz& v = bait.speed;
    cXyz q = p, w{-37.02f, 0.f, 15.011f};
    u32 rock = 0x200;
    auto move = [](const void* actor, cXyz& pos, cXyz vel, float push = 0.f) {
        const cXyz before = pos;
        pos.x += t60c::step(vel.x) + push;
        pos.z += t60c::step(vel.z);
        hybridProjectile::finish(actor, before.x, before.z, pos, vel);
    };
    Motion start{p.y, v.y};
    for (int frame = 0; frame < 40; ++frame) {
        if (frame == 20) { w.x = -w.x; w.z = -w.z; } // reflected rock
        const cXyz a = p, b = q;
        for (int k : {1, 2}) {
            pass(1, 2, k);
            move(&bait, p, v);
            baitStep(bait);
            hybridProjectile::baitContact(&bait);
            move(&rock, q, w);
            // Each sample rounds once from the tick origin, even at sea.
            const double t = k * .5;
            assert(p.x == float(a.x + t * v.x) && p.z == float(a.z + t * v.z));
            assert(q.x == float(b.x + t * w.x) && q.z == float(b.z + t * w.z));
            const Motion expected = start.baitSample(t);
            assert(expected.matches(p.y, v.y));
            if (k == 2) start = expected;
        }
    }
    for (int change = 0; change < 5; ++change) {
        pass(1, 2, 1);
        if (change != 0) move(&bait, p, v, change == 1 ? 4.f : 0.f);
        if (change == 2) p.x += 20.f; // wall correction
        if (change == 3) v.x = -v.x;
        pass(1, 2, 2);
        const float x = p.x, push = change == 4 ? 4.f : 0.f;
        move(&bait, p, v, push);
        assert(p.x == x + (v.x * .5f + push));
    }
    baitContacts();
    fallingRocks();
}

static void nonHybridCompatibility() {
    u32 actor = 0x300;
    const cXyz velocity{10.02f, 0.f, -3.011f};
    for (u32 n : {1u, 2u, 3u, 4u}) for (u32 k = 1; k <= n; ++k) {
        pass(0, n, k);
        assert(!hybridLink::split() && hybridLink::battleThreshold(true));
        const cXyz start{319256.f, 200.f, -190000.f};
        cXyz end{start.x + t60c::step(velocity.x), start.y, start.z + t60c::step(velocity.z)};
        const cXyz expected = end;
        hybridProjectile::finish(&actor, start.x, start.z, end, velocity);
        assert(end.x == expected.x && end.z == expected.z);
    }
}

int main() {
    wwhd_t60_step_counter = UINT32_MAX - 1;
    adverseControls();
    linkArc(19.f, -3.f, -175.f, false);
    linkArc(27.f, -3.f, -175.f, false);
    linkArc(16.8f, -2.4f, -175.f, false);
    // procSideStep_init launch angle in binary angle units.
    linkArc(30.f * float(std::sin(std::numbers::pi * 0x1838 / 32768)), -2.4f, -175.f, false);
    linkArc(19.f, -3.f, -175.f, true);
    linkArc(-174.f, -2.5f, -175.f, false);
    linkArc(-173.f, -2.5f, -175.f, false);
    linkArc(-173.75f, -2.5f, -175.f, false);
    interruptions();
    floorContact(998, 1);
    floorContact(996.5f, 1);
    floorContact(994, 2);
    floorContact(979, 0);
    combat();
    projectiles();
    std::puts("Hybrid player helper invariants passed");
    nonHybridCompatibility();
    std::puts("Non-Hybrid player helper bypass passed");
}
