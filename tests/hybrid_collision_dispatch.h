// Exercise the actual collision list, rejection order, hit flags and
// cross-actor filtering. Only the guest virtual services are synthetic.
#pragma once
#include "d/fork_enemy_server.h"
#include "d/fork_beam_server.h"
#include "d/fork_projectile_server.h"
#include "d/fork_boss_contact.h"
#include "d/fork_pickup_server.h"
#include <tuple>

struct FixtureCross { cXyz cross; unsigned initialized; };
#define crossState (*gabi::at<FixtureCross>(0x300))
static constexpr float zero = 0;
static bool reject, divide;
static unsigned deliveries;
static float reaction, endCap;
#include "hybrid_boss_contacts.h"
static cCcD_GObjInf* getGObjInf(cCcD_Obj* obj, CcObjectVtable*) { return obj; }
static cCcD_GStts* getGStts(cCcD_Stts*, CcStatusVtable*) { return nullptr; }
static cCcD_ShapeAttr* getShapeAttr(cCcD_Obj* obj) {
    auto* shape = gabi::at<cCcD_ShapeAttr>(gabi::ea(obj)+0xf8);
    if (!bossGeometry) shape->__vtbl = gabi::at<CcShapeVtable>(0x400);
    return shape;
}
u32 cCcD_DivideInfo_Chk(cCcD_DivideInfo*,cCcD_DivideInfo*) { return divide; }
void cM3dGAab_CalcCenter(CcAab*,cXyz*) { assert(false); }

template<class R, class... Args> static R fixtureVirtual(u32 code, Args... args) {
    auto a = std::make_tuple(args...);
    if constexpr (sizeof...(Args)==1) {
        auto addr = gabi::ea(std::get<0>(a));
        if (code==1) gabi::at<cCcD_Obj>(addr)->mObjAt.mRPrm = 0;
        if (code==2) gabi::at<cCcD_Obj>(addr)->mObjTg.mRPrm = 0;
    } else if constexpr (sizeof...(Args)==3) {
        // Thin target at X. The production dispatch chooses the segment.
        unsigned from = gabi::ea(std::get<0>(a)) + 0x20;
        if (bossGeometry) return bossCross(from,gabi::ea(std::get<1>(a))+0x20,crossState.cross);
        float x = gabi::load<float>(gabi::ea(std::get<1>(a)) + 0x20);
        crossState.cross.x=x;
        crossState.cross.y=crossState.cross.z=0;
        return gabi::load<float>(from) <= x && x <= gabi::load<float>(from+12)+endCap;
    } else if constexpr (sizeof...(Args)==9) {
        return reject; // ChkAtTgHitAfterCross
    } else if constexpr (sizeof...(Args)==12) {
        // The virtual dispatch receives the source's reaction vector.
        ++deliveries;
        reaction = gabi::load<float>(gabi::ea(std::get<3>(a))+0x7c);
    } else {
        static_assert(sizeof...(Args)==5);
        if constexpr (!std::is_void_v<R>) return 0;
    }
}
#define call_ptr fixtureVirtual
#include "server.inc"
#undef crossState
#undef call_ptr

static void dispatchChecks() {
    auto make = [](unsigned obj, unsigned status, unsigned actor, short profile, bool attack) {
        auto* c = collider(obj,status,actor,actor+7,profile);
        c->__vtbl = gabi::at<CcObjectVtable>(0x500);
        c->__vtbl->ClrAtHit = 1;
        c->__vtbl->ClrTgHit = 2;
        c->mStts->__vtbl = gabi::at<CcStatusVtable>(0x600);
        c->mObjAt.mSPrm = attack ? 3 : 0;
        c->mObjTg.mSPrm = attack ? 0 : 3;
        c->mObjAt.mType = c->mObjTg.mType = 2;
        return c;
    };
    auto* link = make(0x865c,0x2000,0x1000,0xa8,false);
    auto* fast = make(0x4000,0x4200,0x4300,0xbd,false);
    auto* slow = make(0x4400,0x4600,0x4700,0x99,false);
    auto* boko = make(0x582c,0x5a00,0x5000,0x21,true);
    auto* sword = make(0x8c54,0x2000,0x1000,0xa8,true);
    auto* first = make(0x6200,0x6010,0x6000,0xbc,true);
    auto* second = make(0x6400,0x6010,0x6000,0xbc,true);
    auto tick = [](bool closing) {
        ++wwhd_t60_step_counter;
        wwhd_t60_first = !closing;
        wwhd_t60_tick30 = closing;
        reject=false; divide=true; deliveries=0;
    };
    auto check = [](std::initializer_list<cCcD_Obj*> list) {
        auto& scene = *gabi::at<cCcSState>(0xa000);
        scene.mObjCoCount=scene.mObjTgCount=scene.mObjAtCount=scene.mObjCount=0;
        scene.__vtbl = gabi::at<CcServerVtable>(0x700);
        for (auto c : list) scene.Set(c);
        scene.ChkAtTg();
    };
    auto hit = [](cCcD_Obj* c) { return (unsigned(c->mObjTg.mRPrm)&1)!=0; };
    auto atX = [](cCcD_Obj* obj,float x) { gabi::store<float>(gabi::ea(obj)+0x118,x); };
    auto segment = [&](cCcD_Obj* obj,float x,float y) {
        atX(obj,x);
        gabi::store<float>(gabi::ea(obj)+0x124,y);
    };
    using namespace fork60;
    auto* lamp = make(0x1d4bc,0x1df3c,0x1d000,0x1e,false);
    auto* ray = make(0x9128,0x2000,0x1000,0xa8,true);
    segment(ray,0,20);
    ray->mObjAt.mRPrm=1;
    for (int control=0;control<5;control++) {
        tick(false);
        if (control!=1) beam::publish(0x1000,0x1007);
        atX(lamp,control==2 ? 21 : 20);
        lamp->mObjTg.mType=control==3 ? 4 : 2;
        if (control==4) check({lamp});
        else check({lamp,link});
        assert(!hit(lamp) && deliveries==0 && ray->mObjAt.mRPrm==1);
        tick(true);
        assert(beam::lit(0x1d000,0x1d007)==(control==0));
        assert(!beam::lit(0x1d000,0x1d008));
    }
    auto* bone = make(0x1f668,0x1f400,0x1f000,0xbe,false);
    tick(false);
    stalfos::mark(0x1f000,0x1f007);
    segment(first,0,20);
    atX(bone,10);
    check({bone,first});
    assert(!hit(bone) && !deliveries);
    tick(true);
    check({bone,first});
    assert(hit(bone) && deliveries==1);
    // An arrow clipped at 20 still has a round end cap. The virtual
    // shape accepts both contacts. Only the nearer point may be delivered.
    auto* arrow = make(0x104b8,0x10100,0x10000,0x88,true);
    for (float x : {18.f,20.f,20.5f}) {
        tick(false);
        endCap=1;
        segment(arrow,1,20);
        atX(slow,x);
        projectile::mark(0x104b8,projectile::First);
        check({slow,arrow});
        assert(!hit(slow) && deliveries==0);
        tick(true);
        projectile::mark(0x104b8,projectile::Stopped);
        check({arrow,slow});
        assert(hit(slow)==(x<=20) && deliveries==(x<=20));
    }
    endCap=0;
    // Registration order can change mHitObj but cannot erase an accepted
    // claim. A sight-only contact may never become an item owner.
    constexpr unsigned item=0x12000, owner=0x14000, capsule=owner+0x262c8;
    auto* drop=make(item+0x614,item+0x100,item,0xff,false);
    auto* boom=make(capsule,owner+0x100,owner,0x1b0,true);
    auto* tip=make(0x8b1c,0x2000,0x1000,0xa8,true);
    drop->mObjTg.mType=0x42;
    boom->mObjAt.mType=0x40;
    for (bool reverse : {false,true}) for (bool sight : {false,true}) {
        tick(false);
        boom->mObjAt.mSPrm = sight ? 19 : 3;
        atX(drop,5);
        segment(boom,1,7);
        segment(tip,2,8);
        blade::mark(0x8b1c,false,false);
        pickup::mark(item,item+7);
        projectile::mark(capsule,projectile::First);
        if (reverse) check({tip,drop,boom});
        else check({boom,drop,tip});
        assert(hit(drop));
        tick(true);
        assert(pickup::pending(item,pickup::Sword));
        assert(pickup::matches(item,pickup::Sword,0x1000,0x1007));
        assert(pickup::pending(item,pickup::Boomerang)==!sight);
        if (!sight) assert(pickup::matches(item,pickup::Boomerang,owner,owner+7));
    }
    for (bool block : {true,false}) {
        tick(false);
        reject = block;
        segment(boko,-2,37);
        gabi::store<float>(0x5458,33);
        atX(fast,35); atX(slow,20);
        projectile::mark(0x582c,projectile::First);
        check({slow,boko,fast});
        assert(hit(fast)==!block && !hit(slow) && deliveries==!block);
        tick(true);
        segment(boko,-2,72);
        projectile::mark(0x582c,projectile::Continue);
        check({fast,boko,slow});
        assert(hit(slow) && hit(fast)==block && deliveries==1+block);
        assert(gabi::load<float>(0x582c+0x118)==-2);
    }
    // An early miss cannot turn into a retroactive hit on the long chord.
    tick(false);
    segment(boko,-2,37);
    atX(fast,90);
    projectile::mark(0x582c,projectile::First);
    check({boko,fast});
    tick(true);
    segment(boko,-2,72);
    atX(fast,20);
    projectile::mark(0x582c,projectile::Continue);
    check({boko,fast});
    assert(!hit(fast) && !deliveries);

    // A sword starts at midstep. Its second segment can reach the target
    // outside the original broad-phase box. Slow targets retain start form.
    tick(false);
    auto* root = make(0x8b1c,0x2000,0x1000,0xa8,true);
    segment(root,0,1);
    atX(fast,3); atX(slow,3);
    gabi::store<float>(0x13e4,5);
    blade::mark(0x8b1c,true,false);
    check({root,fast,slow});
    assert(!deliveries);
    tick(true);
    divide=false;
    segment(sword,9,4);
    gabi::store<float>(0x13e4,7);
    gabi::store<float>(0x8c54+0x7c,0);
    blade::mark(0x8b1c,false,true);
    check({sword,fast,slow});
    assert(hit(fast) && !hit(slow) && deliveries==1 && reaction==4);
    assert(gabi::load<float>(0x8c54+0x7c)==0);

    for (bool guard : {true,false}) for (bool closing : {false,true}) {
        tick(closing);
        reject = guard && !closing;
        atX(link,3);
        for (auto part : {first,second}) {
            segment(part,1,4);
            wwhd_t60_latch_set(gabi::ea(part)+5,t60_step_counter());
        }
        check({first,link,second});
        assert(deliveries==(closing==guard) && hit(link)==(closing==guard));
    }
#ifdef HYBRID_TEST_BOSS_CONTACTS
    bossChecks(make,tick,check,hit);
#endif
}
