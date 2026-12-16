// Offline. Run tests/hybrid_npc_walk.ps1 to include the actual mover and floor checks.
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <type_traits>
#define GABI_GAME_BUILD 1
#include "d/fork_hybrid.h"

static unsigned mode = 1;
extern "C" {
unsigned wwhd_fork_hybrid() { return mode; }
unsigned wwhd_t60_step_counter, wwhd_t60_steps = 2, wwhd_t60_tick30, wwhd_t60_first = 1;
float wwhd_t60_dt = .5f;
}
struct Vec { float x, y, z; };
using f32 = float;
using u32 = unsigned;
using u16 = unsigned short;
using u8 = unsigned char;
using BOOL = int;
using cXyz = Vec;
struct cBgW { u8 m_flags = 0; } room;
using cBgWMesh = cBgW;
struct MeshPointer {
    cBgW* p = &room;
    cBgW* get() { return p; }
    operator bool() const { return p != nullptr; }
};
struct cBgS_PolyInfo {
    unsigned mPolyIndex = 0, mBgIndex = 0, mActorId = 123;
    MeshPointer mpBgW;
};
struct cBgS_ChkElm {
    enum { USED = 1 };
    unsigned m_flags = USED, m_actor_id = 123;
    MeshPointer m_bgw_base_ptr;
};
struct cBgS {
    enum { INVALID_POLY = 65535, MAX_BG = 1 };
    cBgS_ChkElm m_chk_element[1];
    bool ChkPolySafe(cBgS_PolyInfo*);
};
namespace BgSystemHD {
using cBgS_PolyInfo = ::cBgS_PolyInfo;
using dBgW = cBgW;
struct dBgS : cBgS { bool ChkMoveBG(cBgS_PolyInfo*); } world;
}
static auto* dComIfG_Bgsp() { return &BgSystemHD::world; }
static unsigned dComIfGp_ea() { return 0; }
static cBgW* BgAPI_cBgS_GetBgWPointer(unsigned, cBgS_PolyInfo* p) { return p->mpBgW.get(); }
namespace gabi {
template<class R> R call(unsigned address, BgSystemHD::dBgS* bg, cBgS_PolyInfo* p) {
    if (address == 0x02008254) return bg->ChkPolySafe(p);
    assert(address == 0x024EEABC);
    return bg->ChkMoveBG(p);
}
static float fadds_ppc(float a, float b) { return a + b; }
static float fmuls_ppc(float a, float b) { return a * b; }
static float fsubs_ppc(float a, float b) { return a - b; }
static unsigned ea(const void*) { return 0; }
}
struct Actor {
    struct Place { Vec pos; struct { short y; } angle; } current{}, old{};
    Vec speed{};
    float speedF = 4, gravity = -9, maxFallSpeed = -100;
    unsigned demoActorID = 0, mBsPcId = 7;
    struct { unsigned mCommand; } eventInfo{};
    struct { Vec m_cc_move; } mStts{};
    int moves = 0, corrections = 0;
    float wall = 1e6f, lastSweep = 0;
    struct Ground {
        Actor* a;
        cBgS_PolyInfo m_gnd{};
        bool hit = true;
        bool ChkGroundHit() { return hit; }
        void CrrPos(BgSystemHD::dBgS*) {
            ++a->corrections;
            assert(a->corrections == a->moves);
            assert(t60::dt() == a->lastDt);
            assert(a->speed.y == a->gravity * t60::dt());
            a->lastSweep = a->old.pos.x;
            if (a->current.pos.x > a->wall) a->current.pos.x = a->wall;
            a->current.pos.y = a->speed.y = 0;
        }
    } mObjAcch{this};
    float lastDt = 0;
};
using fopAc_ac_c = Actor;
struct ActorManagerSinCos { float sin, cos; } sincosTable{1, 0};
static Actor* active;
static Actor* actorMngActor(unsigned) { return active; }
template<class T> static T* actorMngView(unsigned address) {
    if constexpr (std::is_same_v<T, cXyz>)
        return address == 0x314 ? &active->current.pos : &active->mStts.m_cc_move;
    else
        return &sincosTable;
}
#include "npc_walk.inc"
static void fopAcM_posMoveF(Actor* a, Vec* push) {
    assert(push == &a->mStts.m_cc_move);
    ++a->moves;
    a->lastDt = t60::dt();
    active = a;
    fopAcM_posMoveFRegister(0, 1);
}
#include "d/actor/fork_npc.h"

static void step(bool first) {
    ++wwhd_t60_step_counter;
    wwhd_t60_first = first;
    wwhd_t60_tick30 = !first;
    wwhd_t60_dt = first ? .5f : 1.f; // whole guard owns tick30
}
int main() {
    Actor a, b;
    a.mStts.m_cc_move = {2, 0, 1};
    b.wall = 1;
    hybridNpc::advance(&a);
    hybridNpc::advance(&b);
    hybridNpc::advance(&a);
    assert(a.moves == 1 && a.corrections == 1 && a.current.pos.x == 3 && a.current.pos.z == .5f);
    assert(b.current.pos.x == 1);
    mode = 2;
    assert(!hybridNpc::midpoint() && !hybridNpc::decide(&a));
    mode = 1;
    step(false);
    a.old = a.current;
    auto* w = hybridNpc::decide(&a);
    assert(w && a.current.pos.x == 0 && a.old.pos.x == 0 && a.speed.x == 0);
    a.speedF = 5;
    int animation = 0;
    hybridNpc::move(&a, w, [&] { assert(t60::dt() == 1); ++animation; });
    assert(animation == 1 && a.corrections == 2 && a.lastSweep == 3 && t60::dt() == 1);
    assert(a.lastDt == .5f);
    assert(a.current.pos.x == 7 && a.current.pos.z == 1 && a.old.pos.x == 0);
    b.wall = 100;
    hybridNpc::move(&b, hybridNpc::decide(&b));
    assert(b.current.pos.x == 3 && b.lastSweep == 1);

    // P2's two direct goal routes. Only the action decides arrival.
    for (float goal : {-2915.f, -3130.f}) {
        Actor n;
        n.speedF = 0;
        n.current.pos = {10, 0, -3000};
        const float dz = goal > -3000 ? 4.f : -4.f;
        step(true);
        hybridNpc::advance(&n, goal);
        assert(n.current.pos.x == 9.5f && n.current.pos.z == -3000 + dz / 2);
        step(false);
        n.old = n.current;
        w = hybridNpc::decide(&n);
        assert(w && n.current.pos.z == -3000);
        n.current.pos.x -= 1;
        n.current.pos.z += dz;
        hybridNpc::move(&n, w);
        assert(n.lastSweep == 9.5f && n.current.pos.z - n.old.pos.z == dz);
        assert(n.current.pos.x - n.old.pos.x == -1 && n.corrections == 2);
    }
    Actor sea;
    sea.speedF = 1.1f;
    float expected = sea.current.pos.x = 200000;
    for (int i = 0; i < 120; ++i) {
        step(true);
        hybridNpc::advance(&sea);
        step(false);
        sea.old = sea.current;
        hybridNpc::move(&sea, hybridNpc::decide(&sea));
        expected += sea.speedF;
        assert(sea.current.pos.x == expected);
    }
    assert(sea.moves == 240);
    Actor c;
    step(true);
    // Actor 123 owns the room in every normal walk above. Same owner,
    // moving mesh with no passenger channel must still stay whole.
    room.m_flags = 1;
    hybridNpc::advance(&c);
    auto& entry = dComIfG_Bgsp()->m_chk_element[0];
    entry.m_actor_id = c.mObjAcch.m_gnd.mActorId = ~0u;
    hybridNpc::advance(&c);
    entry.m_actor_id = c.mObjAcch.m_gnd.mActorId = 123;
    room.m_flags = 0;
    entry.m_flags = 0;
    hybridNpc::advance(&c);
    entry.m_flags = cBgS_ChkElm::USED;
    c.mObjAcch.m_gnd.mpBgW.p = nullptr;
    hybridNpc::advance(&c);
    c.mObjAcch.m_gnd.mpBgW.p = &room;
    c.mObjAcch.m_gnd.mActorId = ~0u;
    hybridNpc::advance(&c);
    c.mObjAcch.m_gnd.mActorId = 123;
    c.eventInfo.mCommand = 1;
    hybridNpc::advance(&c);
    c.eventInfo.mCommand = 0;
    c.demoActorID = 1;
    hybridNpc::advance(&c);
    c.demoActorID = 0;
    c.mObjAcch.hit = false;
    hybridNpc::advance(&c);
    c.mObjAcch.hit = true;
    mode = 2;
    hybridNpc::advance(&c);
    mode = 1;
    wwhd_t60_steps = 1;
    hybridNpc::advance(&c);
    wwhd_t60_steps = 2;
    mode = 0;
    hybridNpc::advance(&c);
    wwhd_t60_steps = 4;
    hybridNpc::advance(&c);
    assert(!c.moves);
    step(false);
    hybridNpc::move(&c, hybridNpc::decide(&c));
    assert(c.moves == 1 && c.current.pos.x == 4 && c.lastDt == 1);
    mode = 1;
    wwhd_t60_steps = 2;
    for (int i = 0; i < 3; ++i) {
        step(true);
        hybridNpc::advance(&c);
        step(false);
        if (i == 0) ++c.mBsPcId;
        if (i == 1) ++wwhd_t60_step_counter;
        if (i == 2) c.current.pos.x = 123;
        assert(!hybridNpc::decide(&c));
    }
    assert(c.current.pos.x == 123);
    step(true);
    hybridNpc::advance(&c);
    step(false);
    w = hybridNpc::decide(&c);
    assert(w);
    c.eventInfo.mCommand = 2;
    c.current.pos.x = 300; // cut placed the actor after the action began
    c.speedF = 0;
    hybridNpc::move(&c, w);
    assert(c.current.pos.x == 300 && c.lastDt == 1);
    std::puts("Hybrid NPC walk checks passed");
}
