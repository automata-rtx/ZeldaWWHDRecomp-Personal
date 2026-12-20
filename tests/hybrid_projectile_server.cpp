// Real guest collider layout and production server filter. Supply a
// synthetic collinear narrow phase and a receiver acceptance decision.
#include "SSystem/SComponent/c_cc_s.h"
#include "d/fork_projectile_server.h"
#include <cassert>
#include <cstdio>
#include <unordered_map>

// Report failed checks to the runner without a modal assertion dialog.
#undef assert
#define assert(ok) do { if (!(ok)) { std::fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#ok); std::exit(1); } } while (0)

extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
unsigned mode = 1, held;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" int wwhd_t60_held(unsigned id) { return held == id; }
unsigned wwhd_t60_steps = 2, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_step_counter;
float wwhd_t60_dt = .5f;
static std::unordered_map<unsigned,unsigned> tags;
void wwhd_t60_latch_set(unsigned k,unsigned t) { tags[k] = t; }
int wwhd_t60_latch_pending(unsigned k,unsigned t) {
    if (tags.count(k) && tags[k] == t) return 1;
    tags.erase(k);
    return 0;
}
static cCcD_Obj* collider(unsigned pos,unsigned st,unsigned actor,unsigned id,short profile) {
    auto* c = gabi::at<cCcD_Obj>(pos);
    auto* status = gabi::at<cCcD_Stts>(st);
    c->mStts = status;
    status->mp_actor = gabi::at<void>(actor);
    status->m_apid = id;
    gabi::store<unsigned>(actor+4,id);
    gabi::store<short>(actor+14,profile);
    return c;
}
static cCcD_Obj* collider(unsigned actor,unsigned offset,unsigned id,short profile) {
    return collider(actor+offset,actor+0x100,actor,id,profile);
}
static void phase(bool closing) {
    ++wwhd_t60_step_counter;
    wwhd_t60_tick30 = closing;
    wwhd_t60_first = !closing;
}
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
#include "hybrid_collision_dispatch.h"

static void stoppedDispatch() {
    using namespace fork60::projectile;
    auto* at=collider(0x35000,0x4b8,25,0x1d8);
    auto* fast=collider(0x36000,0x400,26,0xbd);
    auto* slow=collider(0x37000,0x400,27,0x99);
    const unsigned base=gabi::ea(at);
    auto& scene=*gabi::at<cCcSState>(0x40000);
    scene.__vtbl=gabi::at<CcServerVtable>(0x700);
    for (auto* obj : {at,fast,slow}) {
        obj->__vtbl=gabi::at<CcObjectVtable>(0x500);
        obj->__vtbl->ClrAtHit=1;
        obj->__vtbl->ClrTgHit=2;
        obj->mStts->__vtbl=gabi::at<CcStatusVtable>(0x600);
        obj->mObjAt.mSPrm=obj==at?3:0;
        obj->mObjTg.mSPrm=obj==at?0:3;
        obj->mObjAt.mType=obj->mObjTg.mType=0x4000;
        scene.Set(obj);
    }
    divide=true;
    gabi::store<float>(base+0x118,0);
    gabi::store<float>(base+0x124,120);
    endCap=5;
    for (float point : {95.f,120.f,121.f,-1.f,95.f}) for (bool blocked : {false,true}) {
        deliveries=0;
        reject=blocked;
        // Fast target only enters the old path after the stop. A positive
        // virtual cross can also report a rounded-cap point past the wall.
        gabi::store<float>(gabi::ea(fast)+0x118,150);
        gabi::store<float>(gabi::ea(slow)+0x118,point);
        phase(false);
        mark(base,First);
        scene.ChkAtTg();
        assert(!deliveries && !slow->mObjTg.mRPrm && !at->mObjAt.mRPrm);
        gabi::store<float>(gabi::ea(fast)+0x118,90);
        phase(true);
        mark(base,Stopped);
        scene.ChkAtTg();
        const unsigned hit=!blocked && point>=0 && point<=120;
        assert(deliveries==hit && !fast->mObjTg.mRPrm);
        assert(at->mObjAt.mRPrm==hit && slow->mObjTg.mRPrm==hit);
        if (hit) assert(at->mObjAt.mHitObj.get()==slow && slow->mObjTg.mHitObj.get()==at);
    }

    endCap=0;
    // A shield redirects the arrow during the closing execute. Do not
    // apply the old outgoing segment or the previous target list to it.
    phase(false);
    mark(base,First);
    Sweep outgoing(at);
    assert(outgoing.allow(fast));
    outgoing.accepted();
    phase(true);
    mark(base,First);
    gabi::store<float>(base+0x118,45);
    gabi::store<float>(base+0x124,-105);
    Sweep reflected(at);
    assert(reflected.allow(fast) && !reflected.secondArc());
    assert(reflected.allow(slow));
    auto& contact=*gabi::at<cXyz>(0x800);
    contact.set(-105,0,0);
    assert(reflected.reached(contact));
    contact.set(-106,0,0);
    assert(!reflected.reached(contact));
    contact.set(95,0,0);
    assert(!reflected.reached(contact));
    gabi::store<unsigned>(0x37004,28);
    assert(!reflected.allow(slow));
}

int main() {
    using namespace fork60::projectile;
    assert(VirtualAlloc(PPC_MEM_BASE, 0x50000, 0x3000, 4) == PPC_MEM_BASE);
    constexpr unsigned source = 0x1000;
    auto* enemy = collider(0x30000,0x400,21,0xbd);
    auto* guard = collider(0x30000,0x600,21,0xbd);
    auto* crystal = collider(0x31000,0x400,22,0x1c3);
    auto* slow = collider(0x32000,0x400,23,0x99);
    auto* strike = collider(0x33000,0x400,24,0x136);
    for (unsigned offset : {0x4b8,0x262c8,0x82c}) {
        auto* at = collider(source,offset,11,offset==0x4b8?0x1d8:offset==0x82c?0x1cf:0x1b0);
        const unsigned base = source+offset;
        const unsigned root = source+(offset==0x82c?0x458:0x314);
        const float shaft = offset==0x4b8?50:offset==0x82c?4:0;
        auto crosses = [&](Sweep& s,cCcD_Obj* tg,float x) {
            if (!s.allow(tg)) return false;
            bool hit = s.cross([&] {
                return x>=gabi::load<float>(base+0x118) && x<=gabi::load<float>(base+0x124);
            });
            assert(gabi::load<float>(base+0x118)==0);
            return hit;
        };
        for (bool accepted : {false,true}) {
            phase(false);
            gabi::store<float>(root,100);
            gabi::store<float>(base+0x118,0);
            gabi::store<float>(base+0x124,100+shaft);
            mark(base,First);
            Sweep first(at);
            assert(!first.allow(slow));
            auto* bat=collider(0x38000,0x98c,33,0xd7);
            auto* st=collider(0x39000,0x668,34,0xbe);
            assert(!first.allow(bat));
            fork60::keese::mark(0x38000,33);
            fork60::stalfos::mark(0x39000,34);
            assert(first.allow(bat) && !first.allow(st));
            auto* bone=collider(0x39668,0x3962c,0x39000,34,0xbe);
            assert(!first.allow(bone)); // Detached parts only accept the split blade.
            fork60::stalfos::intact(0x39000,34);
            auto* rope=collider(0x3a478,0x3a43c,0x3a000,35,0x5b);
            auto* otherRope=collider(0x3a5a8,0x3a43c,0x3a000,35,0x5b);
            constexpr unsigned span=0x19000, left=span+0x5a8+3*0x680+0x3a4;
            auto* bridge=collider(left,span+0x14aa8,span,36,0x59);
            assert(!first.allow(bridge));
            fork60::rope::markBridge(left,36);
            assert(crosses(first,bridge,50));
            if (accepted) first.accepted();
            assert(first.allow(bone) && !first.allow(rope));
            fork60::rope::mark(0x3a000,35,3);
            assert(crosses(first,rope,50));
            if (accepted) first.accepted();
            held=22;
            assert(!first.allow(crystal));
            held=0;
            assert(!crosses(first,crystal,101+shaft)); // no prediction
            assert(crosses(first,guard,100+shaft));
            if (accepted) first.accepted();
            phase(true);
            gabi::store<float>(root,200);
            gabi::store<float>(base+0x124,200+shaft);
            mark(base,Continue);
            Sweep last(at);
            assert(crosses(last,bridge,120)==!accepted && !crosses(last,bridge,50));
            assert(crosses(last,rope,120)==!accepted);
            assert(crosses(last,otherRope,120) && !crosses(last,otherRope,50));
            assert(!crosses(last,strike,99)); // would hit on the long chord
            assert(crosses(last,slow,99));
            assert(crosses(last,strike,101+shaft));
            assert(crosses(last,crystal,200+shaft));
            assert(!crosses(last,crystal,201+shaft));
            assert(crosses(last,enemy,110)==!accepted);
            assert(crosses(last,guard,110)==!accepted);
        }
        phase(false);
        mark(base,First);
        Sweep mid(at);
        assert(mid.allow(enemy));
        mid.accepted();
        phase(true);
        mark(base,Stopped);
        Sweep stop(at);
        assert(stop.allow(slow) && !stop.allow(strike) && !stop.allow(enemy));
        phase(false);
        mark(base,First);
        Sweep next(at);
        assert(next.allow(enemy));
        next.accepted();
        phase(true);
        mark(base,Continue);
        Sweep end(at);
        assert(!end.allow(enemy));
        gabi::store<unsigned>(0x30004,42);
        assert(!end.allow(enemy)); // stale status
        enemy->mStts->m_apid=42;
        assert(end.allow(enemy)); // new receiver
        collider(0x30000,0x400,21,0xbd);
        collider(source,offset,12,0x1d8);
        Sweep replacement(at);
        assert(replacement.allow(enemy) && !replacement.secondArc());
        phase(false);
        assert(Sweep(at).allow(slow)); // unmarked sight
        mark(base,First);
        for (unsigned m : {0,2}) {
            mode=m;
            assert(Sweep(at).allow(slow));
        }
        mode=1;
    }
    stoppedDispatch();
    std::puts("Projectile server selection, clipped dispatch, acceptance and identity checks passed");
}
