// Offline collision handoff. Use actual guest layouts and synthetic memory.
#include "SSystem/SComponent/c_cc_s.h"
#include "d/fork_blade_server.h"
#include "d/actor/d_a_player_at_t60.h"
#include "hybrid_checks.h"
#include <cassert>
#include <cmath>
#include <unordered_map>
#include <cstdio>
// A failed check should exit the offline suite without a modal dialog.
#undef assert
#define assert(ok) do { if (!(ok)) { std::fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#ok); std::exit(1); } } while (0)
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
unsigned mode = 1, held = 0;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" int wwhd_t60_held(unsigned id) { return held == id; }
unsigned wwhd_t60_steps = 2, wwhd_t60_first = 1, wwhd_t60_tick30 = 0, wwhd_t60_step_counter = 12;
float wwhd_t60_dt = .5f;
static std::unordered_map<unsigned,unsigned> tags;
void wwhd_t60_latch_set(unsigned k,unsigned t) { tags[k] = t; }
int wwhd_t60_latch_pending(unsigned k,unsigned t) {
    if (tags.count(k) && tags[k] == t) return 1;
    tags.erase(k);
    return 0;
}

static cCcD_Obj* collider(unsigned pos, unsigned status, unsigned actor, unsigned process, short profile) {
    auto* c = gabi::at<cCcD_Obj>(pos);
    auto* st = gabi::at<cCcD_Stts>(status);
    c->mStts = st;
    st->mp_actor = gabi::at<void>(actor);
    st->m_apid = process;
    gabi::store<unsigned>(actor+4, process);
    gabi::store<short>(actor+14, profile);
    return c;
}
// Simulate only the API calls made by Link's submission branch. Real
// guest offsets and the actual registration bits feed the server filter.
namespace {
namespace LinkItemConstants { enum { daPyItem_SWORD_e=1 }; }
namespace LinkCollisionConstants { enum { daPyRFlg0_UNK1=1, daPyProc_CUT_TURN_e=2, daPyProc_CUT_ROLL_e=3 }; }
namespace LinkCollisionApi {
    static int spinMoves;
    void StartCAt(cCcD_Obj*,void*) { ++spinMoves; }
    void MoveCAt(cCcD_Obj*,void*) { ++spinMoves; }
    void bgmNowKaitengiri() {}
}
static int registered, masses, moves;
void LinkCollision_setCollider(cCcD_Obj* obj) {
    if (obj->mObjAt.mSPrm & 1) ++registered;
}
void LinkCollision_setMass(cCcD_Obj* obj) {
    if (obj->mObjAt.mSPrm & 1) ++masses;
}
struct Segment : cCcD_Obj { unsigned char pad[0x138-sizeof(cCcD_Obj)]; };
static_assert(sizeof(Segment)==0x138);
static void setSwordAtCollision() { ++moves; }
static void submit(unsigned link, int mCurProc, unsigned rflg, int mEquipItem=1) {
    auto& mAtCyl = *gabi::at<cCcD_Obj>(link+0x78bc);
    auto* mAtCps = gabi::at<Segment>(link+0x7b1c);
    auto& mOldSwordTopPos = *gabi::at<cXyz>(link+128);
    auto& mOldSwordRootPos = *gabi::at<cXyz>(link+184);
    struct { unsigned pos; } current{};
    unsigned mResetFlg0=rflg;
    int proc;
    registered=masses=moves=LinkCollisionApi::spinMoves=0;
    #include "submit.inc"
}
}
#define HYBRID_TEST_BOSS_CONTACTS
#include "hybrid_collision_dispatch.h"

// Actor and server translation units use different views of guest memory.
void orcaChecks();
void rallyChecks();
static auto& lessonServer = *gabi::at<cCcSState>(0xa000);
void lessonCollider(u32 obj,u32 status,u32 actor,u32 id,short profile) {
    auto* c=collider(obj,status,actor,id,profile);
    c->__vtbl=gabi::at<CcObjectVtable>(0x500);
    c->__vtbl->ClrAtHit=1;
    c->__vtbl->ClrTgHit=2;
    c->mStts->__vtbl=gabi::at<CcStatusVtable>(0x600);
}
void lessonSet(u32 obj) { lessonServer.Set(gabi::at<cCcD_Obj>(obj)); }
void lessonBegin(bool block) {
    if (!lessonActive)
        lessonServer.mObjCount=lessonServer.mObjAtCount=lessonServer.mObjTgCount=lessonServer.mObjCoCount=0;
    lessonServer.__vtbl=gabi::at<CcServerVtable>(0x700);
    divide=true;
    reject=block;
    lessonActive=true;
}
void lessonMove() {
    t60_set_dt(1); // execute restored the scene dt before the collision pass
    if (fork60::step()) lessonServer.Move();
    hybridCheck("sword-handoff",!lessonServer.mObjCount && !lessonServer.mObjTgCount &&
                !lessonServer.mObjAtCount,"Move retained collision lists");
}

int main() {
    using namespace fork60::blade;
    SetErrorMode(3);
    assert(VirtualAlloc(PPC_MEM_BASE, 0x50000, 0x3000, 4) == PPC_MEM_BASE);
    constexpr unsigned link = 0x1000, base = link + 0x7b1c;
    auto* sword = collider(base, 0x2000, link, 25, 0xa8);
    auto* edge = collider(base+0x138, 0x2000, link, 25, 0xa8);
    auto* inner = collider(base+0x270, 0x2000, link, 25, 0xa8);
    auto* enemy = collider(0x3000, 0x3100, 0x3200, 35, 0xbd);
    auto* other = collider(0x3300, 0x3400, 0x3500, 36, 0xce);
    auto* slow = collider(0x3600, 0x3700, 0x3800, 37, 0x99);
    // Tip follows (-1,0) -> (0,1) -> (1,0). The long chord
    // intersects (0,0) but misses (0.5,0.5) on the second segment.
    gabi::store<float>(base+0x124, 0);
    gabi::store<float>(base+0x128, 1);
    mark(base, false, false);
    Sweep first(sword);
    constexpr unsigned deck=0x21000;
    auto* rope0=collider(deck+0x478,deck+0x43c,deck,68,0x5b);
    auto* rope1=collider(deck+0x5a8,deck+0x43c,deck,68,0x5b);
    auto* rope2=collider(deck+0x6d8,deck+0x43c,deck,68,0x5b);
    assert(!first.allow(rope0));
    fork60::rope::mark(deck,68,5); // Rope 1 has an unread hit.
    assert(!first.allow(rope1) && first.allow(rope0));
    first.accepted();
    constexpr unsigned span=0x30000, left=span+0x5a8+3*0x680+0x3a4;
    auto* nearRope=collider(left,span+0x14aa8,span,69,0x59);
    auto* farRope=collider(left+0x130,span+0x14aa8,span,69,0x59);
    assert(!first.allow(nearRope));
    fork60::rope::markBridge(left,69);
    fork60::rope::markBridge(left+0x130,69);
    assert(first.allow(nearRope));
    first.accepted();
    assert(first.allow(farRope));
    constexpr unsigned bat=0x11000, skeleton=0x15000;
    auto* batBody=collider(bat+0x98c,bat+0x400,bat,42,0xd7);
    auto* batAttack=collider(bat+0x734,bat+0x400,bat,42,0xd7);
    auto* head=collider(skeleton+0x668,skeleton+0x400,skeleton,43,0xbe);
    auto* lastBone=collider(skeleton+0x668+6*0x12c,skeleton+0x400,skeleton,43,0xbe);
    auto* weapon=collider(skeleton+0x668+7*0x12c,skeleton+0x400,skeleton,43,0xbe);
    assert(!first.allow(batBody) && !first.allow(head));
    fork60::keese::mark(bat,42);
    fork60::stalfos::mark(skeleton,43);
    assert(first.allow(batBody) && !first.allow(batAttack));
    assert(first.allow(lastBone) && !first.allow(weapon));
    held=43;
    assert(!first.allow(head));
    held=0;
    assert(first.allow(head));
    first.accepted();
    for (short profile : {0xbc, 0xbf, 0xce, 0x136, 0x1c3}) {
        gabi::store<short>(0x320e, profile);
        assert(first.allow(enemy));
    }
    gabi::store<short>(0x320e, 0xbd);
    assert(first.allow(enemy) && !first.secondArc());
    first.accepted();
    assert(!first.allow(slow));
    held = 36;
    assert(!first.allow(other));
    held = 0;
    assert(first.allow(other)); // geometry miss, do not spend a hit
    ++wwhd_t60_step_counter;
    wwhd_t60_tick30 = 1;
    wwhd_t60_first = 0;
    mark(base, false, false);
    for (auto* part : {edge, inner}) {
        const unsigned p = gabi::ea(part) + (part == edge ? 0x118 : 0x124);
        gabi::store<float>(p, -1.f);
        gabi::store<float>(p+4, 0.f);
        Sweep last(part);
        assert(!last.allow(nearRope) && last.allow(farRope) && last.secondArc());
        assert(!last.allow(rope0));
        assert(last.allow(rope2) && last.secondArc());
        assert(!last.allow(lastBone)); // one victim, even on another bone
        assert(!last.allow(enemy));
        assert(last.allow(other) && last.secondArc());
        auto onSegment = [&](float x, float y) {
            return last.cross([&] {
                const float x0 = gabi::load<float>(p), y0 = gabi::load<float>(p+4);
                return (x-x0)*y0 + (y-y0)*(1-x0) == 0;
            });
        };
        assert(onSegment(.5f,.5f) && !onSegment(0,0));
        assert(gabi::load<float>(p) == -1 && gabi::load<float>(p+4) == 0);
        assert(last.allow(slow) && !last.secondArc() && onSegment(0,0));
    }
    mark(base, false, true);
    Sweep extra(edge);
    assert(!extra.allow(slow) && extra.allow(other));
    enemy->mStts->m_apid = 99;
    assert(!extra.allow(enemy)); // stale collision status
    gabi::store<unsigned>(0x3204, 99);
    assert(extra.allow(enemy)); // new process at reused address
    mark(base, true, false);
    assert(!Sweep(edge).paired);
    ++wwhd_t60_step_counter;
    assert(!Sweep(edge).base); // bottle reuse
    assert(!splitTarget({skeleton,43},0xbe,head,true));
    assert(!splitTarget({bat,42},0xd7,batBody,true));
    mark(base, false, false);
    assert(!Sweep(edge).paired);
    auto* cylinder = collider(link+0x78bc, 0x2000, link, 25, 0xa8);
    // Two physical velocities (1,2) then (3,-1) in half a stock tick.
    // Capsule reach is intentionally different from raw blade travel.
    // The callback observes the phase-specific impulse, in original units.
    for (bool spin : {false,true}) for (bool opens : {false,true}) {
        const unsigned a = spin ? link+0x78bc : base;
        const unsigned pos = spin ? a+0x118 : link+0x3e4;
        auto set = [](unsigned p, float x, float y) {
            gabi::store<float>(p,x);
            gabi::store<float>(p+4,y);
        };
        auto expect = [](const Sweep& s, unsigned part, float x, float y) {
            const unsigned v = part + 0x7c;
            const float beforeX = gabi::load<float>(v), beforeY = gabi::load<float>(v+4);
            int count = 0;
            s.deliver([&] {
                assert(gabi::load<float>(v)==x && gabi::load<float>(v+4)==y);
                ++count;
            });
            assert(count==1 && gabi::load<float>(v)==beforeX && gabi::load<float>(v+4)==beforeY);
        };
        ++wwhd_t60_step_counter;
        wwhd_t60_first=1; wwhd_t60_tick30=0;
        set(pos,11,12);
        set(a+0x7c,opens ? 0 : 1,opens ? 0 : 2);
        mark(a,opens,false);
        Sweep mid(spin?cylinder:sword);
        assert(mid.allow(other));
        expect(mid,a,opens?0:2,opens?0:4);
        ++wwhd_t60_step_counter;
        wwhd_t60_first=0; wwhd_t60_tick30=1;
        set(pos,14,11);
        mark(a,false,opens && !spin);
        for (unsigned i=0;i<(spin?1u:3u);++i) {
            unsigned part=a+i*0x138;
            set(part+0x7c,opens?0:spin?3:4,opens?0:spin?-1:1);
            Sweep close(gabi::at<cCcD_Obj>(part));
            assert(close.allow(other));
            expect(close,part,6,-2);
            if (close.allow(slow)) expect(close,part,opens?0:4,opens?0:1);
            assert(close.allow(other));
            expect(close,part,6,-2);
        }
    }
    for (unsigned forkMode : {0u,1u}) for (bool spin : {false,true}) for (bool opens : {false,true}) {
        ::mode=forkMode;
        const int proc=spin?2:0;
        const int count=spin||opens?1:3;
        ++wwhd_t60_step_counter;
        wwhd_t60_first=1; wwhd_t60_tick30=0;
        s_lkT60At.valid=true; s_lkT60At.start=opens;
        submit(link,proc,opens);
        assert(registered==int(forkMode)*count && masses==registered);
        assert(moves+LinkCollisionApi::spinMoves==int(forkMode));
        Sweep early(spin?cylinder:sword);
        assert(bool(early.base)==bool(forkMode));
        if (forkMode) { assert(early.allow(other)); early.accepted(); }
        ++wwhd_t60_step_counter;
        wwhd_t60_first=0; wwhd_t60_tick30=1;
        submit(link,proc,0);
        assert(registered==(forkMode && !spin?3:count) && masses==registered);
        assert(moves+LinkCollisionApi::spinMoves==1);
        Sweep end(spin?cylinder:sword);
        assert(end.allow(slow) && end.allow(other)==!forkMode);
        if (!spin && forkMode) {
            Sweep trailing(edge);
            assert(trailing.allow(slow)==!opens && trailing.allow(enemy) && trailing.secondArc());
        }
    }
    ++wwhd_t60_step_counter;
    wwhd_t60_first=1; wwhd_t60_tick30=0;
    submit(link,0,0,0);
    assert(!registered && !masses && !moves);
    for (bool opens : {false,true}) {
        ++wwhd_t60_step_counter;
        wwhd_t60_first=1; wwhd_t60_tick30=0;
        s_lkT60At.valid=true; s_lkT60At.start=opens;
        gabi::store<unsigned short>(link+0x69b0,0x33);
        submit(link,0,opens,0x33);
        assert(registered==(opens?1:3) && !masses && moves==1);
        Sweep swing(sword);
        assert(swing.base && swing.bossOnly && !swing.allow(other) && swing.allow(other,true));
        swing.accepted();
        ++wwhd_t60_step_counter;
        wwhd_t60_first=0; wwhd_t60_tick30=1;
        submit(link,0,0,0x33);
        assert(registered==3 && masses==(opens?1:3) && moves==1);
        Sweep close(sword);
        assert(close.allow(slow) && !close.allow(other,true));
        Sweep arc(edge);
        assert(arc.allow(slow)==!opens && arc.allow(enemy,true) && arc.secondArc());
    }
    gabi::store<unsigned short>(link+0x69b0,0);
    ::mode = 0;
    assert(!Sweep(sword).base);
    ::mode = 2;
    assert(!Sweep(sword).base);
    ::mode = 1;
    dispatchChecks();
    assert(VirtualAlloc(PPC_MEM_BASE+0x101f0000,0x10000,0x3000,4)==PPC_MEM_BASE+0x101f0000);
    orcaChecks();
    rallyChecks();
    return hybridResults();
}
