// Separate offline executable. Real server and guest layout, synthetic
// collinear CrossAtTg and engine services from the blade dispatch fixture.
#include "SSystem/SComponent/c_cc_s.h"
#include "d/fork_pickup_server.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
#undef assert
#define assert(ok) do { if (!(ok)) { std::fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#ok); std::exit(1); } } while (0)
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
static unsigned fixtureMode=1;
extern "C" unsigned wwhd_fork_hybrid() { return fixtureMode; }
extern "C" int wwhd_t60_held(unsigned) { return 0; }
unsigned wwhd_t60_steps = 2, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_step_counter;
float wwhd_t60_dt = .5f;
static std::unordered_map<unsigned,unsigned> tags;
void wwhd_t60_latch_set(unsigned k, unsigned t) { tags[k] = t; }
int wwhd_t60_latch_pending(unsigned k, unsigned t) {
    if (tags.count(k) && tags[k] == t) return 1;
    tags.erase(k);
    return 0;
}
static cCcD_Obj* collider(unsigned pos, unsigned status, unsigned actor, unsigned process, short profile) {
    auto* c = gabi::at<cCcD_Obj>(pos);
    c->mStts = gabi::at<cCcD_Stts>(status);
    c->mStts->mp_actor = gabi::at<void>(actor);
    c->mStts->m_apid = process;
    gabi::store<unsigned>(actor+4, process);
    gabi::store<short>(actor+14, profile);
    c->__vtbl = gabi::at<CcObjectVtable>(0x500);
    c->__vtbl->ClrAtHit = 1;
    c->__vtbl->ClrTgHit = 2;
    c->mStts->__vtbl = gabi::at<CcStatusVtable>(0x600);
    return c;
}
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
#include "hybrid_collision_dispatch.h"

int main() {
    using namespace fork60;
    using namespace fork60::pickup;
    assert(VirtualAlloc(PPC_MEM_BASE, 0x60000, 0x3000, 4) == PPC_MEM_BASE);
    constexpr unsigned link = 0x1000, item = 0x20000, boomActor = 0x30000, cps = boomActor+0x262c8;
    auto* sword = collider(link+0x7b1c,0x2000,link,11,0xa8);
    auto* drop = collider(item+0x614,item+0x5d8,item,12,0xff);
    auto* shot = collider(cps,boomActor+0x2628c,boomActor,13,0x1b0);
    auto* body = collider(link+0x765c,0x2000,link,11,0xa8);
    drop->mObjTg.mSPrm = sword->mObjAt.mSPrm = shot->mObjAt.mSPrm = 3;
    drop->mObjTg.mType = 0x42;
    sword->mObjAt.mType = 2;
    shot->mObjAt.mType = 0x40;
    auto tick = [&](bool close) {
        ++wwhd_t60_step_counter;
        wwhd_t60_tick30 = close;
        wwhd_t60_first = !close;
        deliveries = 0;
        reject = false;
        divide = true;
        blade::mark(link+0x7b1c,false,false);
        projectile::mark(cps,close ? projectile::Continue : projectile::First);
        gabi::store<float>(boomActor+0x314,close ? 16 : 8);
        for (auto* obj : {sword,shot}) {
            gabi::store<float>(gabi::ea(obj)+0x118,0);
            gabi::store<float>(gabi::ea(obj)+0x124,close ? 16 : 8);
        }
    };
    auto run = [&](float x, std::initializer_list<cCcD_Obj*> list) {
        auto& scene = *gabi::at<cCcSState>(0xa000);
        scene.mObjCoCount=scene.mObjTgCount=scene.mObjAtCount=scene.mObjCount=0;
        scene.__vtbl = gabi::at<CcServerVtable>(0x700);
        gabi::store<float>(item+0x614+0x118,x);
        scene.Set(drop);
        for (auto* obj : list) scene.Set(obj);
        scene.ChkAtTg();
    };
    for (bool closing : {false,true}) for (bool reverse : {false,true}) {
        tick(false);
        mark(item,12);
        // x(t)=16t. Stationary thin target at x=4 or 12, t=.25 or .75.
        if (closing) {
            run(12,{shot,sword});
            assert(!deliveries);
            tick(true);
            mark(item,12);
        }
        if (reverse) run(closing ? 12 : 4,{sword,shot});
        else run(closing ? 12 : 4,{shot,sword});
        assert(deliveries == 2 && drop->mObjTg.mHitObj.get() == (reverse ? shot : sword));
        assert(allowCo(body,drop) && allowCo(drop,body));
        tick(!closing);
        assert(pending(item,Sword) && matches(item,Sword,link,11));
        assert(pending(item,Boomerang) && matches(item,Boomerang,boomActor,13));
        record(item,Delivery,8,12);
        run(12,{sword,shot});
        assert(!deliveries && allowCo(body,drop));
        gabi::store<unsigned>(link+4,21);
        assert(!allowCo(drop,body));
        gabi::store<unsigned>(link+4,11);
    }
    // Rejection, sight-only, wrong source, stale item and script-only
    // registrations cannot create an intermediate claim.
    for (int i=0;i<5;++i) {
        tick(false);
        if (i != 4) mark(item,12);
        reject = i==0;
        if (i==1) shot->mObjAt.mSPrm = 3 | cCcD_AtSPrm_NoTgHitInfSet_e;
        if (i==2) gabi::store<unsigned>(boomActor+4,66);
        if (i==3) gabi::store<unsigned>(item+4,88);
        run(4,{shot});
        assert(!(unsigned(drop->mObjTg.mRPrm)&1));
        shot->mObjAt.mSPrm = 3;
        gabi::store<unsigned>(boomActor+4,13);
        gabi::store<unsigned>(item+4,12);
        tick(true);
        assert(!pending(item,Boomerang));
        mark(item,12);
        run(i==0 ? 12 : 4,{shot});
        // No retroactive hit at 4. A rejected attack can still reach 12.
        assert(deliveries==unsigned(i==0));
    }
    // Real native Move immediately before the rate changes. Preserve both
    // identities even when the second attack overwrites the first hit slot.
    for (unsigned n : {1u,2u,4u}) for (bool reverse : {true,false})
    for (int control : {0,1,2,3}) {
        fixtureMode=n==1;
        wwhd_t60_steps=n;
        wwhd_t60_dt=1.f/n;
        tick(true);
        if (control!=1) mark(item,12);
        reject=control==2;
        if (control==3) shot->mObjAt.mSPrm |= cCcD_AtSPrm_NoTgHitInfSet_e;
        if (reverse) run(12,{shot,sword}); else run(12,{sword,shot});
        shot->mObjAt.mSPrm=3;
        fixtureMode=1;
        wwhd_t60_steps=2;
        wwhd_t60_dt=.5f;
        tick(false);
        assert(registered(item,12,t60_step_counter()-1)==(control!=1));
        assert(pending(item,Sword)==(control==0 || control==3));
        assert(pending(item,Boomerang)==(control==0));
        if (!control) assert(matches(item,Sword,link,11) && matches(item,Boomerang,boomActor,13));
    }
    std::puts("Hybrid pickup collision dispatch passed");
}
