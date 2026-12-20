// Offline Windows test. From the repo root:
// clang++ -std=c++20 -static -ffp-contract=off -Iruntime/include -Idecomp/wwhd_src/include -Idecomp/tools/verify/include tests/hybrid_link_contacts.cpp -o build/hybrid_link_contacts.exe
#define GABI_GAME_BUILD 1
#include "d/actor/d_a_player_main_05.h"
#include "d/actor/d_a_player_bghit_t60.h"
#include "d/actor/d_a_player_crawl_t60.h"
#include "d/actor/d_a_player_jumpfall_t60.h"
#include "d/actor/d_a_player_landline_t60.h"
#include <cassert>
#include <cstdio>
#include <unordered_map>
#include "hybrid_reference.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
u32 wwhd_fork_hit_stop_steps;
static unsigned mode;
extern "C" void ppc_trap(Cpu*, uint32_t) { std::abort(); }
static std::unordered_map<u32, u32> latches;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" void wwhd_t60_latch_set(u32 key, u32 stamp) { latches[key] = stamp; }
extern "C" int wwhd_t60_latch_pending(u32 key, u32 stamp) {
    return latches.contains(key) && latches.at(key) == stamp;
}
using Bg = dBgS_Acch;
static void step(unsigned k, unsigned m = 1, unsigned n = 2) {
    mode = m;
    wwhd_t60_steps = n;
    wwhd_t60_stepk = k;
    wwhd_t60_dt = 1.f / n;
    wwhd_t60_first = k == 1;
    wwhd_t60_tick30 = k == n;
    if (m != 2) ++wwhd_t60_step_counter;
}

static void crawl(daPy_lk_c* p) {
    p->mCurProc = 0x10;
    p->mAcch.m_flags = Bg::GROUND_HIT;
    for (unsigned k : {1u, 2u}) {
        step(k);
        lkT60Crawl_begin(p);
        assert(!lkT60Crawl_skip() && !lkT60Crawl_moveSkip());
        lkT60Crawl_open();
        assert(t60::dt() == .5f);
        lkT60Crawl_close(TRUE);
        assert(lkT60Crawl_moveOpen() == 0);
        p->current.pos.z = p->current.pos.z + 3.f;
        lkT60Crawl_show(p);
        assert(p->current.pos.z == 3.f * k);
    }
    step(1);
    lkT60Crawl_begin(p);
    assert(!lkT60Crawl_skip());
    p->mProcVar6 = 1;
    step(2);
    lkT60Crawl_begin(p);
    assert(lkT60Crawl_skip() && !lkT60Crawl_moveSkip() && lkT60Crawl_moveOpen() == 0);
    p->mProcVar6 = 0;
    for (int proc : {0x0f, 0x11}) {
        p->mCurProc = proc;
        assert(lkT60Crawl_isWhole(p));
    }
    p->mCurProc = 0x10;
    p->mModeFlg = 0x04000000;
    assert(lkT60Crawl_isWhole(p));
    p->mModeFlg = 0;
    p->mProcVar6 = 1;
    assert(lkT60Crawl_isWhole(p));
    p->mProcVar6 = 0;
    for (int hit : {Bg::ROOF_HIT, Bg::WALL_HIT, Bg::WATER_IN}) {
        p->mAcch.m_flags = Bg::GROUND_HIT | hit;
        assert(lkT60Crawl_isWhole(p));
    }
    p->mAcch.m_flags = Bg::GROUND_HIT;
    for (unsigned n : {1u, 2u, 4u}) {
        step(1, 0, n);
        assert(!hybridLink::crawlStep() && lkT60Crawl_isWhole(p));
        assert(lkT60Crawl_skip() == (n > 1));
    }
}

// Supply the ordinary unweighted posMoveFromFootPos inputs to the real
// flight and position helpers. Keep this separate from the stock oracle.
static bool moveHalf(daPy_lk_c* p, hybridLink::Flight& flight) {
    auto& pos = p->current.pos;
    const float dt = t60::dt();
    const float before = p->speed.y;
    float speed = before + p->gravity * dt;
    if (speed < p->maxFallSpeed) speed = p->maxFallSpeed;
    double dy = speed * dt + (speed - before) * (1 - dt) * .5f;
    float base = pos.y;
    const bool resumed = flight.advance(p, pos.y, before, p->gravity, p->maxFallSpeed, false, speed, dy, base);
    p->speed.y = speed;
    const float start[3] = {pos.x, pos.y, pos.z};
    const double delta[3] = {0, dy, 25 * dt}, velocity[3] = {0, 0, 25};
    const float push[3] = {2, 0, 0};
    float mid[3], out[3];
    if (!hybridLink::remainder.add(p, start, delta, mid))
        lkT60_posAdd(start, delta, velocity, mid);
    assert(lkT60_posAddCc(mid, push, out));
    pos.x = out[0];
    pos.y = out[1];
    pos.z = out[2];
    return resumed;
}

static void startKnockback(daPy_lk_c* p, float launch) {
    auto& pos = p->current.pos;
    auto& old = p->old.pos;
    p->mCurProc = 0x68;
    p->mProcVar3 = 1;
    p->mAcch.m_flags = Bg::LINE_CHECK;
    p->gravity = -13;
    p->maxFallSpeed = -100;
    p->speed.y = launch;
    old.x = pos.x = 0;
    old.y = pos.y = 20;
    old.z = pos.z = 0;
}

static void freeKnockback(daPy_lk_c* p) {
    // Include ascent, both phases of reaching the cap and terminal travel.
    for (float launch : {19.f, -47.f, -90.f}) {
        startKnockback(p, launch);
        hybridLink::Flight flight{};
        for (unsigned half = 1; half <= 22; ++half) {
            step(half % 2 ? 1 : 2);
            assert(!lkT60Crawl_isWhole(p) && !lkT60Ld_skip(p));
            const bool resumed = moveHalf(p, flight);
            assert(resumed == (half % 2 == 0));
            const double t = half * .5;
            const auto expected = hybridReference::semiImplicitArc(20, launch, -13, -100, t);
            const auto& pos = p->current.pos;
            // Small dyadic inputs and results are exact in float.
            assert(pos.y == expected.position && p->speed.y == expected.velocity);
            assert(pos.x == 2 * half && pos.z == 25 * t);
        }
    }
}

static void knockback(daPy_lk_c* p, u32 contact, bool leaveGround = false) {
    step(1);
    startKnockback(p, -47);
    hybridLink::Flight flight{};
    auto& pos = p->current.pos;
    auto& old = p->old.pos;
    assert(!lkT60Crawl_isWhole(p) && !lkT60Ld_skip(p));
    lkT60Crawl_begin(p);
    assert(!lkT60Crawl_moveSkip());
    lkT60Land::frameStart(p, 7, false);
    const auto mid = hybridReference::semiImplicitArc(20, -47, -13, -100, .5);
    moveHalf(p, flight);
    lkT60Land::begin(Bg::LINE_CHECK, old, pos, 7, false);
    assert(pos.y == mid.position && p->speed.y == mid.velocity);
    assert(pos.y <= 0 && pos.z >= 9);
    const bool ground = contact == Bg::GROUND_HIT;
    if (ground) p->speed.y = 0;
    pos.y = 0; // simulated early contact
    pos.z = 9; // line clipped the first half's horizontal move
    lkT60Land::end(contact, old, pos);
    p->mAcch.m_flags = contact;
    p->mOldSpeed.y = mid.velocity;
    lkT60Bg::midpoint.checked(p, 7, Bg::LINE_CHECK, 20, false);
    old.x = pos.x;
    old.y = 0;
    old.z = pos.z;
    step(2);
    assert(lkT60Bg::decisionBegin(p, 7));
    assert(hybridLink::remainder.active(p) && lkT60Bg::midpoint.landing == ground);
    lkT60Land::bodyPos(0, 0, 0, 7);
    assert(!lkT60Ld_skip(p));
    lkT60Ld_open();
    assert(t60::dt() == .5f);
    const auto afterClip = hybridReference::semiImplicitArc(0, ground ? 0 : mid.velocity, -13, -100, .5);
    const bool resumed = moveHalf(p, flight);
    assert(!resumed && pos.y == afterClip.position && p->speed.y == afterClip.velocity);
    lkT60Land::begin(Bg::LINE_CHECK | contact, old, pos, 7, false);
    float vy = p->speed.y;
    lkT60Land::wallSegSpeedBegin(vy);
    // The next check starts at the clip. A replay would start behind it.
    assert(old.z == 9 && old.y == 0 && pos.y == afterClip.position && pos.z == 21.5f);
    constexpr float obstacleZ = 18;
    assert(old.z < obstacleZ && pos.z >= obstacleZ);
    const float fraction = (obstacleZ - old.z) / (pos.z - old.z);
    assert(old.y + (pos.y - old.y) * fraction < -.5f && pos.x == 4);
    // Leaving a thin tread after landing must not restore the old fall.
    const bool landed = ground && !leaveGround;
    if (landed) {
        pos.y = 0;
        vy = 0;
    }
    lkT60Land::wallSegSpeedEnd(vy);
    lkT60Land::end(landed ? Bg::GROUND_HIT : 0, old, pos);
    assert(old.z == 9 && old.y == 0);
    p->speed.y = vy;
    lkT60Land::fallSpeed(p, landed ? Bg::GROUND_HIT : 0);
    assert(p->speed.y == (landed ? 0 : afterClip.velocity));
    p->mAcch.m_flags = contact;
    assert(!lkT60Crawl_isWhole(p));
    p->mAcch.m_flags = 0;
    p->mProcVar3 = 3;
    assert(lkT60Crawl_isWhole(p));
    p->mProcVar3 = 1;
    step(1, 0, 4);
    assert(lkT60Crawl_isWhole(p) && lkT60Ld_skip(p));
}

static void wall(daPy_lk_c* p, int proc, unsigned m, u32 extra, bool live) {
    auto& flags = p->mAcch.m_flags;
    auto* c = p->mAcchCir;
    p->mCurProc = proc;
    step(1, m);
    const u32 tag = t60_step_counter();
    flags = c[0].m_flags = 0;
    lkT60Bg::begin(flags, c[0].m_flags, c[1].m_flags, c[2].m_flags, tag);
    lkT60Land::frameStart(p, tag, false);
    step(2, m);
    flags = Bg::WALL_HIT | extra;
    c[0].m_flags = dBgS_AcchCir::WALL_HIT;
    lkT60Bg::begin(flags, c[0].m_flags, c[1].m_flags, c[2].m_flags, tag);
    assert(!flags && !c[0].m_flags);
    assert(!lkT60Bg::entryHideBegin(flags, gabi::ea(&p->mCurProc), tag));
    assert(bool(flags & Bg::WALL_HIT) == live && bool(c[0].m_flags) == live);
    lkT60Bg::end(flags, c[0].m_flags, c[1].m_flags, c[2].m_flags);
    assert(flags == (Bg::WALL_HIT | extra) && c[0].m_flags);
    if (live) {
        p->mCurProc = 0x2b;
        lkT60Land::bodyPos(0, 0, 0, tag);
        assert(!lkT60Land::s_rec.valid);
    }
}

#ifdef HYBRID_LINK_BRANCHES
#include "hybrid_link_terrain.h"
#endif

static void battleGround(daPy_lk_c* p) {
    for (int proc : {0x49,0x5d,0x5e,0x61,0x62,0x63}) {
        for (int ctrl : {0,1,2,3,4}) {
            p->mCurProc = proc;
            p->mProcVar6 = ctrl == 1 ? 0 : 1;
            p->mOldSpeed.y = ctrl == 2 ? 4.f : -4.f;
            p->mAcch.m_flags = Bg::GROUND_HIT | (ctrl == 3 ? Bg::GRND_NONE : 0);
            step(1);
            lkT60Bg::midpoint.checked(p, 8, 0, 1, false);
            step(2);
            if (ctrl == 4) p->mCurProc = 4;
            const bool landing = ctrl == 0 || (ctrl == 1 && proc != 0x5d);
            assert(lkT60Bg::decisionBegin(p,8) == landing);
            assert(hybridLink::remainder.active(p) == landing);
            lkT60Bg::end(p->mAcch.m_flags, p->mAcchCir[0].m_flags, p->mAcchCir[1].m_flags, p->mAcchCir[2].m_flags);
        }
    }
    p->mProcVar6 = p->mAcch.m_flags = 0;
}

int main() {
    // Two private, zero-filled guest pages for Link and the frame counter.
    for (u32 ea : {0x10000000u, 0x101f0000u}) {
        void* mem = VirtualAlloc(ppc_ptr(ea), 65536, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        assert(mem == ppc_ptr(ea));
    }
    auto* p = gabi::at<daPy_lk_c>(0x10000000);
    battleGround(p);
    crawl(p);
    freeKnockback(p);
    knockback(p, Bg::GROUND_HIT);
    knockback(p, Bg::GROUND_HIT, true);
    knockback(p, Bg::LINE_CHECK_HIT);
    wall(p, 0x24, 1, 0, true);
    wall(p, 0x27, 1, 0, true);
    wall(p, 0x27, 1, Bg::GROUND_HIT, false);
    wall(p, 0x68, 1, 0, false);
    wall(p, 0x24, 0, 0, false);
    hybridLink::AirControl air{};
    // A cap reached before half-time still owes the rest of the
    // distance, and the published midpoint remains at the cap.
    step(2);
    assert(air.finish(p, 16.875f, 17, 17, .4f) == 17);
    const float first = .5f * (17 + air.correction);
    assert(first == 8.53125f);
    step(1);
    assert(air.finish(p, 17, 17, 17, .4f) == 17);
    assert(first + .5f * (17 + air.correction) == 17);
    for (int invalid : {0,1}) {
        step(1);
        air.finish(p, 14, 14.2f, 17, .4f);
        if (invalid) p->mBsPcId = p->mBsPcId + 1;
        else step(2);
        step(2);
        air.finish(p, 14.2f, 14.4f, 17, .4f);
        assert(air.partial && air.correction > 0);
    }
    for (bool reverse : {false, true}) {
        step(1);
        assert(lkT60_jumpFallTest(true));
        float mid = air.finish(p, 14.625f, 14.825f, 17, .4f);
        assert(mid == 14.825f);
        step(1, 2);
        assert(!hybridLink::split());
        step(2);
        assert(!lkT60_jumpFallTest(true));
        if (reverse) assert(air.finish(p, mid, mid - .4f, 0, .8f) == mid - .4f);
        else assert(air.finish(p, mid, mid + .2f, 17, .4f) == 14.625f + .4f);
    }
#ifdef HYBRID_LINK_BRANCHES
    terrainTests(static_cast<LinkFixture*>(p));
#endif
    std::puts("Hybrid Link contacts passed");
}
