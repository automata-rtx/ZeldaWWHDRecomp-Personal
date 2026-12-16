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
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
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

static void moveHalf(cXyz& pos, double dy) {
    const float start[3] = {pos.x, pos.y, pos.z};
    const double delta[3] = {0, dy, 12.5}, velocity[3] = {0, 0, 25};
    const float push[3] = {2, 0, 0};
    float mid[3], out[3];
    lkT60_posAdd(start, delta, velocity, mid);
    assert(lkT60_posAddCc(mid, push, out));
    pos.x = out[0];
    pos.y = out[1];
    pos.z = out[2];
}

static void knockback(daPy_lk_c* p, u32 contact) {
    step(1);
    auto& pos = p->current.pos;
    auto& old = p->old.pos;
    p->mCurProc = 0x68;
    p->mProcVar3 = 1;
    p->mAcch.m_flags = Bg::LINE_CHECK;
    p->gravity = -13;
    p->maxFallSpeed = -100;
    p->speed.y = -47;
    old.x = pos.x = 0;
    old.y = pos.y = 20;
    old.z = pos.z = 0;
    assert(!lkT60Crawl_isWhole(p) && !lkT60Ld_skip(p));
    lkT60Crawl_begin(p);
    assert(!lkT60Crawl_moveSkip());
    lkT60Land::frameStart(p, 7, false);
    moveHalf(pos, -28.375);
    assert(pos.x == 2 && pos.y == -8.375f && pos.z == 12.5f);
    assert(!lkT60Land::begin(Bg::LINE_CHECK, old, pos, 7, false));
    pos.y = 0; // simulated early contact
    pos.z = 9; // line clipped the first half's horizontal move
    lkT60Land::end(contact, old, pos);
    old.x = pos.x;
    old.y = 0;
    old.z = pos.z;
    step(2);
    assert(!lkT60Ld_skip(p));
    lkT60Ld_open();
    assert(t60::dt() == .5f);
    moveHalf(pos, -4.875);
    assert(lkT60Land::begin(Bg::LINE_CHECK | contact, old, pos, 7, false));
    float vy = -6.5f;
    lkT60Land::wallSegSpeedBegin(vy);
    assert(vy == -60 && old.y == 20 && old.z == 0 && pos.y == -40 && pos.z == 25 && pos.x == 4);
    lkT60Land::wallSegSpeedEnd(vy);
    lkT60Land::end(0, old, pos);
    assert(old.z == 9 && old.y == 0);
    p->speed.y = vy;
    lkT60Land::fallSpeed(p, 0); // missed ledge, continue falling
    assert(p->speed.y == -60);
    p->mAcch.m_flags = contact;
    assert(lkT60Crawl_isWhole(p));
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

int main() {
    // Two private, zero-filled guest pages for Link and the frame counter.
    for (u32 ea : {0x10000000u, 0x101f0000u}) {
        void* mem = VirtualAlloc(ppc_ptr(ea), 65536, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        assert(mem == ppc_ptr(ea));
    }
    auto* p = gabi::at<daPy_lk_c>(0x10000000);
    crawl(p);
    knockback(p, Bg::GROUND_HIT);
    knockback(p, Bg::LINE_CHECK_HIT);
    wall(p, 0x24, 1, 0, true);
    wall(p, 0x27, 1, 0, true);
    wall(p, 0x27, 1, Bg::GROUND_HIT, false);
    wall(p, 0x68, 1, 0, false);
    wall(p, 0x24, 0, 0, false);
    hybridLink::AirControl air{};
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
    std::puts("Hybrid Link contacts passed");
}
