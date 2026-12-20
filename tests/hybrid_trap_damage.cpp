// Run hybrid_trap_damage.ps1. Engine services and the guest cylinder
// resource are synthetic. Both participants use their HD collision layout.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <tuple>
#include <unordered_map>
#include "d/actor/d_a_obj_trap.h"
#include "SSystem/SComponent/c_cc_s.h"
#include "d/fork_enemy_server.h"
#include "d/fork_beam_server.h"
#include "d/fork_projectile_server.h"
#include "d/fork_boss_contact.h"
#include "d/actor/d_a_player_hybrid.h"
enum { dCcG_AtSPrm_NoConHit_e=1, dCcG_AtSPrm_StopNoConHit_e=4, dCcG_TgSPrm_NoConHit_e=2 };
#include "hybrid_stalfos_shield.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d step %u: %s\n",__LINE__,t60_step_counter(),#x); std::exit(1); } } while (0)
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
void ppc_trap(Cpu*,u32) { std::abort(); }
extern "C" void decomp_lcall(Cpu*,u32,u32,uint64_t*) { std::abort(); }
void gmem_call(Cpu*,u32,int,int,int) { std::abort(); }
unsigned wwhd_fork_hit_stop_steps = 0;
unsigned wwhd_t60_steps=2, wwhd_t60_step_counter=20, wwhd_t60_first, wwhd_t60_tick30;
float wwhd_t60_dt=.5f;
static unsigned hybrid=1, held;
extern "C" unsigned wwhd_fork_hybrid() { return hybrid; }
extern "C" int wwhd_t60_held(unsigned id) { return id==held; }
static std::unordered_map<unsigned,unsigned> tags;
void wwhd_t60_latch_set(unsigned k,unsigned v) { tags[k]=v; }
int wwhd_t60_latch_pending(unsigned k,unsigned v) { return tags.count(k) && tags[k]==v; }
static constexpr unsigned player=0x10000, body=player+0x765c, hazard=0x20000;
static auto& scene=*gabi::at<cCcSState>(0x30000);
static auto& trap=*gabi::at<daObjTrap_c>(hazard);
static auto& linkBody=*gabi::at<dCcD_Cyl>(body);
static auto& linkActor=*gabi::at<fopAc_ac_c>(player);
static unsigned delivered;
static constexpr float G_CM3D_F_ABS_MIN=0x1p-18f, l_half=.5f, zero=0;
static float cM3dSDK_sqrtfHD(float f) { return std::sqrt(f); }
static void copyVectorWords(u32 src,u32 dst) { gabi::at<cXyz>(dst)->copy(*gabi::at<cXyz>(src)); }
static void trapCylinderCenter(cM3dGCyl* c,cXyz* p) { c->mCenter.copy(*p); }
static void submit(void*);
void daObjTrap_c::init_mtx() {}
static void trapMoveBackground(dBgW*) { CHECK(false); }
static struct TrapInfo { void* mCollision; } info;
static TrapInfo* trapGameInfo(){return &info;}
static void trapSetCollision(void*,TrapCylinder* c){submit(c);}
#include "cylinder.inc"

static void submit(void* obj) {
    auto* c=gabi::at<cCcD_Obj>(gabi::ea(obj));
    c->__vtbl=gabi::at<CcObjectVtable>(0x500);
    c->__vtbl->ClrAtHit=1;
    c->__vtbl->ClrTgHit=2;
    c->mStts->__vtbl=gabi::at<CcStatusVtable>(0x600);
    scene.Set(c);
}
static void clearTarget(dCcD_GObjInf* obj) {
    obj->mObjTg.mRPrm=obj->mGObjTg.mRPrm=obj->mObjTg.mHitObj=0;
    obj->mStts->m_dmg=0;
}
static cCcD_GObjInf* getGObjInf(cCcD_Obj* o,CcObjectVtable*) { return o; }
static cCcD_GStts* getGStts(cCcD_Stts*,CcStatusVtable*) { return nullptr; }
static cCcD_ShapeAttr* getShapeAttr(cCcD_Obj* o) {
    auto* shape=gabi::at<cCcD_ShapeAttr>(gabi::ea(o)+0xf8);
    if (gabi::load<unsigned>(gabi::ea(o)+0x114)!=0x1004b160)
        shape->__vtbl=gabi::at<CcShapeVtable>(0x400);
    return shape;
}
u32 cCcD_DivideInfo_Chk(cCcD_DivideInfo*,cCcD_DivideInfo*) { return 1; }
void cM3dGAab_CalcCenter(CcAab*,cXyz*) { CHECK(false); }
struct TestCross { cXyz cross; unsigned initialized; };
#define crossState (*gabi::at<TestCross>(0x300))
template<class R,class... Args> static R service(u32 code,Args... args) {
    auto v=std::make_tuple(args...);
    auto obj=[&](auto* p){return gabi::at<dCcD_GObjInf>(gabi::ea(p));};
    if constexpr (sizeof...(Args)==1) {
        auto* o=obj(std::get<0>(v));
        if (code==1) o->mObjAt.mRPrm=o->mGObjAt.mRPrm=0;
        if (code==2) clearTarget(o);
    } else if constexpr (sizeof...(Args)==3) {
        auto cyl=[](auto* p){return gabi::at<cM3dGCyl>(gabi::ea(p)+0x20);};
        return cM3d_Cross_CylCylPosition(cyl(std::get<0>(v)),cyl(std::get<1>(v)),std::get<2>(v));
    } else if constexpr (sizeof...(Args)==9) {
        auto *at=obj(std::get<3>(v)), *tg=obj(std::get<4>(v));
        auto *s=at->mStts.get(), *t=tg->mStts.get();
        shieldFixture::args={t,s,t,&crossState.cross};
        return shieldFixture::server.ChkAtTgHitAfterCross(std::get<1>(v),std::get<2>(v),at,tg,s,t,s);
    } else if constexpr (sizeof...(Args)==12) {
        auto *at=obj(std::get<3>(v)), *tg=obj(std::get<4>(v));
        auto *s=at->mStts.get(), *t=tg->mStts.get();
        shieldFixture::args={t,s,t,&crossState.cross};
        shieldFixture::server.SetAtTgGObjInf(std::get<1>(v),std::get<2>(v),at,tg,at,tg,s);
        ++delivered;
    } else {
        static_assert(sizeof...(Args)==5);
        if constexpr (!std::is_void_v<R>) return 0;
        else {
            auto *at=obj(std::get<1>(v)), *tg=obj(std::get<2>(v));
            shieldFixture::server.CalcTgPlusDmg(at,tg,at->mStts.get(),tg->mStts.get());
        }
    }
}
#define call_ptr service
#include "server.inc"
#undef call_ptr
#undef crossState

namespace receipt {
struct Receipt {
    decltype(linkBody.mObjTg)& mObjTg=linkBody.mObjTg;
    dCcD_GObjTg& mGObjTg=linkBody.mGObjTg;
    enum { kHit=1, dCcG_TgRPrm_HitNoActor_e=1 };
    unsigned findActor(unsigned id){return id==trap.mBsPcId ? hazard : 0;}
    u32 ChkTgHit();
    u32 GetTgHitObj();
};
namespace LinkMotionConstants {
enum { ModeFlg_DAMAGE=8, ModeFlg_SWIM=16, ModeFlg_IN_SHIP=32, daPyItem_BOKO_e=100,
       JA_SE_OBJ_COL_N_BDY_MPLT, JA_SE_OBJ_COL_SWS_NMTLP, JA_SE_OBJ_COL_NWHP_NMTL,
       JA_SE_OBJ_COL_SWM_NSWL, daPyProc_CROUCH_DEFENSE_e, fpcNm_NZ_e, AT_TYPE_BOMB=32 };
}
namespace LinkCollisionConstants {
enum { ModeFlg_DAMAGE=8, daPyProc_GUARD_SLIP_e=13, daPyProc_CROUCH_DEFENSE_SLIP_e=109,
       daPyProc_VOMIT_WAIT_e=15 };
}
namespace LinkActionConstants { enum {daPyRFlg0_UNK80000=0x80000}; }
struct LinkActionDamageActor { u8 padding[14]; be<s16> mDamageActorType; };
static bool hero;
static struct Play { float mItemLifeCount; int mMiniGameType; } play;
static Play& LinkActionPlay(){ return play; }
namespace LinkActionApi {
static unsigned getCollisionActor(u32 tg) {
    auto* o=gabi::at<dCcD_GObjInf>(tg-0x94);
    auto* at=gabi::at<dCcD_GObjInf>(o->mObjTg.mHitObj);
    return gabi::ea(at->mStts->mp_actor.get());
}
static double squareMagnitude(cXyz* v){return v->x*v->x+v->y*v->y+v->z*v->z;}
static double sqrtWide(double x){return std::sqrt(x);}
static unsigned getHeroModeManager(unsigned){return 0;}
static bool isHeroMode(unsigned){return hero;}
}
namespace LinkMotionApi { static unsigned getTgHitObjSe(dCcD_Cyl*){return 0;} }
static void cXyz_mi(cXyz* a,cXyz* d,cXyz* b){shieldFixture::PSVECSubtract(a,b,d);}
static void linkCopyPositionWords(u32 dst,cXyz* p){gabi::at<cXyz>(dst)->copy(*p);}
static void PSVECScale(cXyz* a,cXyz* b,float f){b->set(a->x*f,a->y*f,a->z*f);}
static float cM_ssin(int a){CHECK(!a);return 0;}
static float cM_scos(int a){CHECK(!a);return 1;}
using shieldFixture::cM_atan2s;
static bool lkT60_countStep(){return t60::first_step();}
static bool dComIfGp_checkPlayerStatus0(int,int){return false;}
static unsigned dComIfGs_ea(){return 0;}
static int dComIfGs_getSelectEquip(int){return 0;}
static void LinkCollision_setCollider(dCcD_Cyl* o){submit(o);}
struct Receiver {
    dCcD_Cyl& mCyl=linkBody;
    dCcD_Stts& mStts=*mCyl.mStts.get();
    be<s16>& mDamageWaitTimer=*gabi::at<be<s16>>(0x800);
    actor_place& current=linkActor.current;
    csXyz& shape_angle=linkActor.shape_angle;
    unsigned mBsPcId=73,mModeFlg=0,mCurProc=0,mEquipItem=0,mResetFlg0=0,mNoResetFlg1=0;
    int mTinkleShieldTimer=0,mGrabItemOffsetY=0,emitters=0,sounds=0,rupees=0;
    struct { int mDemoMode=0; } mDemo;
    struct { gptr<fopAc_ac_c>& mActor=*gabi::at<gptr<fopAc_ac_c>>(0x810); } mActorKeepGrab;
    enum {dCcG_At_Spl_UNK8=8};
    unsigned noResetFlg1(){return mNoResetFlg1;}
    int LK_upperIdx(){return 0;}
    void resetActAnimeUpper(int,float){CHECK(false);}
    void resetPriTextureAnime(){CHECK(false);}
    bool LK_cylChkTgHit(){return Receipt{}.ChkTgHit();}
    unsigned LK_cylGetTgHitGObj(){return Receipt{}.GetTgHitObj();}
    bool LK_checkPlayerFly(){return false;}
    int LK_dmType(){return 0;}
    bool checkNormalDamage(unsigned d){return d!=0;}
    void freeRopeItem(){}
    void freeHookshotItem(){}
    void deleteEquipItem(int){CHECK(false);}
    void setDamageEmitter(){++emitters;}
    void LK_changePlayer(){}
    void seStartOnlyReverb(unsigned){++sounds;}
    void setDamageRupee(float){++rupees;}
    void setDamagePointWait(float){CHECK(false);}
    void setDashDamage(){CHECK(false);}
    int procElecDamage_init(void*){CHECK(false);return 0;}
    int procDamage_init(){CHECK(false);return 0;}
    int procCrouchDefenseSlip_init(){return 2;}
    int procGuardSlip_init(){return 3;}
    int procLargeDamage_init(int,int,int,int);
    BOOL checkSuccessGuard(int);
    BOOL setDamagePoint(float);
    cXyz* getDamageVec(dCcD_GObjInf*);
    void registerBody();
    int receive();
};
#include "link.inc"
}

static void reset() {
    std::memset(PPC_MEM_BASE+player,0,0x20000);
    hybrid=1; held=0; receipt::hero=false; receipt::play={};
    wwhd_t60_steps=2; wwhd_t60_dt=.5f;
    *gabi::at<be<s16>>(0x800)=0;
    trap.mProcName=trap.mProfName=0x87;
    trap.mStts.mp_actor=&trap;
    trap.mBsPcId=trap.mStts.m_apid=41;
    trap.mCyl.mStts=&trap.mStts;
    linkActor.mProcName=linkActor.mProfName=0xa8;
    linkBody.mStts=gabi::at<dCcD_Stts>(player+0x7620);
    linkBody.mStts->mp_actor=&linkActor;
    linkActor.mBsPcId=linkBody.mStts->m_apid=73;
    // Controlled masks, radii, Atp and large-damage reaction. The resource
    // initializer itself lives in guest data, outside this offline test.
    trap.mCyl.mObjAt.mSPrm=5;
    trap.mCyl.mAtp=3;
    trap.mCyl.mGObjAt.mSpl=6;
    linkBody.mObjTg.mSPrm=0xd;
    trap.mCyl.mAtType=linkBody.mTgType=0x1000000;
    trap.mCyl.mCyl.mRadius=6;
    linkBody.mCyl.mRadius=4;
    trap.mCyl.mCyl.mHeight=80;
    linkBody.mCyl.mHeight=40;
    scene.__vtbl=gabi::at<CcServerVtable>(0x700);
    wwhd_t60_step_counter+=4;
}
static void begin(bool close) {
    ++wwhd_t60_step_counter;
    wwhd_t60_tick30=close;
    wwhd_t60_first=!close;
    delivered=0;
    scene.mObjAtCount=scene.mObjTgCount=scene.mObjCoCount=scene.mObjCount=0;
}
static void dispatch(receipt::Receiver& r,float x,float tx,float ty=0,bool reverse=false) {
    linkActor.current.pos.set(x,0,0);
    linkBody.mCyl.mCenter.copy(linkActor.current.pos);
    trap.current.pos.set(tx,ty,0);
    if (reverse) r.registerBody();
    trapGeometry(&trap);
    if (!reverse) r.registerBody();
    CHECK(trap.mCyl.mCyl.mCenter.y==ty-40 && trap.mCyl.mCyl.mCenter.x==tx);
    scene.ChkAtTg();
}
static void crossing(bool close,bool trapFirst,int protection) {
    reset();
    receipt::Receiver r;
    receipt::hero=protection==1;
    r.mTinkleShieldTimer=protection==2;
    linkBody.mGObjTg.mSPrm=protection==3;
    // Independent reference in half-step units k. Separation = 8-32*k.
    // |separation| <= 10 only on [-1/16,9/16]. A single sample at k=0
    // hits. Reading the next pose reverses the horizontal reaction.
    for (int k=-1;k<=0;++k) {
        begin(k==0?close:!close);
        dispatch(r,-4*k,28*k-8,0,!trapFirst);
        CHECK(delivered==unsigned(k==0));
        CHECK(r.LK_cylChkTgHit()==(k==0));
    }
    CHECK(linkBody.mObjTg.mHitObj==gabi::ea(&trap.mCyl));
    CHECK(trap.mCyl.mObjAt.mHitObj==body && trap.mCyl.mObjAt.mRPrm==1);
    CHECK(r.mStts.m_dmg==(protection==3?0:3));
    CHECK(!r.mDamageWaitTimer && !receipt::play.mItemLifeCount);
    begin(!close);
    if (trapFirst) trap.current.pos.x=20;
    int reaction=r.receive();
    CHECK(receipt::play.mItemLifeCount==(protection==1?-6:protection?0:-3));
    CHECK(r.rupees==(protection==2));
    if (protection==3) {
        CHECK(reaction==3 && r.sounds==1 && !r.emitters && !r.mDamageWaitTimer);
        return;
    }
    CHECK(reaction==-1 && r.emitters==1 && r.current.angle.y==0x4000);
    CHECK(linkBody.mGObjTg.mRVec.x==10 && linkBody.mGObjTg.mRVec.y==0);
    CHECK(r.mDamageWaitTimer==30);
    dispatch(r,-4,20);
    CHECK(!delivered && !r.LK_cylChkTgHit());
    // Four DAMAGE half-steps freeze recovery. Stay overlapped right up
    // to expiry, then re-enter on the first eligible registration.
    for (int i=1;i<=64;++i) {
        begin(i%2?close:!close);
        r.mModeFlg=i>=2 && i<=5?8:0;
        CHECK(!r.receive());
        int elapsed=i-(i<2?0:i<=5?i-1:4);
        CHECK(r.mDamageWaitTimer==30-elapsed/2);
        dispatch(r,-4,4);
        CHECK(delivered==unsigned(i==64));
    }
    begin(close);
    CHECK(r.receive()==-1 && r.emitters==2 && r.current.angle.y==-0x4000);
}
static void eligibility() {
    // Suppressing a failed candidate would lose the only eligible close.
    for (int reason=0;reason<11;++reason) {
        reset();
        receipt::Receiver r;
        begin(false);
        float y=0, x=-8;
        switch (reason) {
        case 0: held=73; break;
        case 1: held=41; break;
        case 2: r.mModeFlg=8; break;
        case 3: r.mDamageWaitTimer=1; break;
        case 4: r.mCurProc=13; break;
        case 5: linkBody.mTgType=2; break;
        case 6: trap.mCyl.mGObjAt.mSPrm=1; trap.mStts.mAtOldApid=73; break;
        case 7: trap.mStts.m_apid=40; break;
        case 8: r.mStts.m_apid=72; break;
        case 9: x=-10.125f; break;
        case 10: y=80.125f; break;
        }
        dispatch(r,0,x,y);
        CHECK(!delivered && !r.LK_cylChkTgHit() && !r.mStts.m_dmg);
        begin(true);
        r.mCurProc=r.mModeFlg=0;
        r.mDamageWaitTimer=0;
        trap.mStts.m_apid=41;
        r.mStts.m_apid=73;
        linkBody.mTgType=trap.mCyl.mAtType;
        trap.mStts.mAtOldApid=0;
        dispatch(r,0,-10,80);
        CHECK(delivered==1 && r.LK_cylChkTgHit());
        begin(false);
        CHECK(r.receive()==-1 && receipt::play.mItemLifeCount==-3);
    }
}
static void overlapping() {
    // Keep Tg enabled to isolate the server from recovery and guard slip.
    for (bool shield : {false,true}) for (int replace=0;replace<3;++replace) {
        reset();
        receipt::Receiver r;
        linkBody.mGObjTg.mSPrm=shield;
        begin(false);
        dispatch(r,0,-6);
        CHECK(delivered==1 && r.LK_cylChkTgHit());
        CHECK((linkBody.mGObjTg.mRPrm&2)==unsigned(2*shield));
        begin(true);
        if (replace==1) {
            trap.mBsPcId=trap.mStts.m_apid=42;
            CHECK(!r.LK_cylChkTgHit() && !r.receive());
        }
        if (replace==2) r.mBsPcId=linkActor.mBsPcId=r.mStts.m_apid=74;
        dispatch(r,0,-4);
        CHECK(delivered==unsigned(replace!=0));
        CHECK(r.LK_cylChkTgHit()==bool(replace));
        begin(false);
        dispatch(r,0,14);
        CHECK(!delivered && !fork60::trap::wwhd_fork_trap_contact.target);
        begin(true);
        dispatch(r,0,6);
        CHECK(delivered==1);
    }
    // Only the body has an extra reader. Other masks retain their close.
    reset();
    auto& other=*gabi::at<dCcD_Cyl>(body+0x130);
    other.mStts=linkBody.mStts;
    other.mObjTg.mSPrm=0xd;
    other.mTgType=linkBody.mTgType;
    other.mCyl.mRadius=4;
    other.mCyl.mHeight=40;
    for (bool close : {false,true}) {
        begin(close);
        submit(&other);
        trapGeometry(&trap);
        scene.ChkAtTg();
        CHECK(delivered==unsigned(close));
    }
}
static void directionControls() {
    for (int variant=0;variant<7;++variant) {
        reset();
        receipt::Receiver r;
        begin(false);
        switch (variant) {
        case 0: hybrid=0; break;
        case 1: wwhd_t60_steps=1; break;
        case 2: trap.mProfName=0x1a8; break;
        case 3: trap.mCyl.mGObjAt.mVec.set(0,0,7); break;
        case 4: r.mResetFlg0=0x80000; break;
        }
        dispatch(r,0,-8);
        CHECK(delivered==1);
        if (variant==5) fork60::trap::clear(body); // negative control, live origin reverses
        begin(true);
        trap.current.pos.x=24;
        linkActor.current.pos.x=-10;
        CHECK(r.receive()==-1);
        auto& v=linkBody.mGObjTg.mRVec;
        if (variant==3) CHECK(v.x==0 && v.z==7);
        else if (variant==4) CHECK(v.x==0 && v.z==-10);
        else CHECK(v.x==(variant==6?10:-10));
    }
}
// Exercise both native ChkShield calls through real cylinder geometry.
// After a brief overlap, Link turns 180 degrees and is already out of reach.
static void bossGuard() {
    CHECK(VirtualAlloc(PPC_MEM_BASE+0x10040000,0x10000,0x3000,4)==PPC_MEM_BASE+0x10040000);
    for (bool facing:{false,true}) for (bool change:{false,true}) {
        reset();
        trap.mProcName=trap.mProfName=0xee;
        auto guard=player+0x6996;
        linkBody.mGObjTg.mSPrm=9;
        linkBody.mGObjTg.mpShieldFrontRangeYAngle=guard;
        gabi::store<unsigned>(gabi::ea(&trap.mCyl)+0x114,0x1004b160);
        gabi::store<unsigned>(gabi::ea(&linkBody)+0x114,0x1004b160);
        trap.mCyl.mCyl.mCenter.set(0,0,6);
        gabi::store<float>(gabi::ea(&trap)+0x384,6);
        begin(true); submit(&trap.mCyl); scene.ChkAtTg();
        begin(false);
        linkBody.mCyl.mCenter.set(0,0,0);
        gabi::store<short>(guard,facing?0:-32768);
        submit(&linkBody); scene.ChkAtTg();
        begin(true);
        linkBody.mCyl.mCenter.set(0,0,-50);
        gabi::store<short>(guard,(facing!=change)?0:-32768);
        submit(&linkBody); submit(&trap.mCyl); scene.ChkAtTg();
        CHECK(delivered==1);
        CHECK((linkBody.mGObjTg.mRPrm&2)==unsigned(2*facing));
        CHECK(linkBody.mStts->m_dmg==(facing?0:3));
        CHECK(!fork60::boss::wwhd_fork_boss_guard.target);
        CHECK(gabi::load<short>(guard)==((facing!=change)?0:-32768));
    }
}
int main() {
    SetErrorMode(3);
    CHECK(VirtualAlloc(PPC_MEM_BASE,0x50000,0x3000,4)==PPC_MEM_BASE);
    for (bool close : {false,true}) for (bool first : {false,true})
        for (int p=0;p<4;++p) crossing(close,first,p);
    eligibility();
    overlapping();
    directionControls();
    bossGuard();
    std::puts("Trap contact, Link response, recovery, duplicate, hold and reuse controls passed");
}
