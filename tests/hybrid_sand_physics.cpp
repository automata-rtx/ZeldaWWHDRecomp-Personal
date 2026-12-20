// Real midpoint dispatch through the actor's return, then the closing
// prologue and displacement code. Stub terrain, matrix and model services.
#include "d/actor/d_a_bpw.h"
#include "d/actor/d_a_bl_boss.h"
#include "d/actor/d_a_pw.h"
#include "d/actor/d_a_pw_hybrid.h"
#include "d/d_cc_effcnt_t60.h"
#include "d/actor/d_a_bpw_hybrid.h"
#include "d/actor/d_a_bwd_bpw_step.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cassert>
#include <algorithm>
using namespace gabi;
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
static unsigned mode=1;
unsigned wwhd_fork_hit_stop_steps=0;
unsigned wwhd_t60_steps=2,wwhd_t60_tick30=0,wwhd_t60_first=1,wwhd_t60_step_counter=100;
float wwhd_t60_dt=.5f;
extern "C" unsigned wwhd_fork_hybrid(){return mode;}
static std::unordered_map<unsigned,unsigned> tags;
extern "C" void wwhd_t60_latch_set(unsigned key,unsigned value) { tags[key]=value; }
extern "C" int wwhd_t60_latch_pending(unsigned key,unsigned value) {
    if (!tags.count(key)) return 0;
    if (tags[key]==value) return 1;
    tags.erase(key); return 0;
}
void gmem_stack_fresh(unsigned a,unsigned n,unsigned) { std::memset(PPC_MEM_BASE+a,0,n); }
void ppc_trap(Cpu*,uint32_t) { std::abort(); }
static void phase(bool close) {
    ++wwhd_t60_step_counter;
    wwhd_t60_first=!close; wwhd_t60_tick30=close;
    wwhd_t60_dt=.5f;
}
static auto* p=at<bpw_class>(0x20000);
static auto* poe=at<pw_class>(0x30000);
static auto* other=at<pw_class>(0x34000);
static unsigned search_by_id(unsigned id) {
    if (!id || id==0xffffffffu) return 0;
    if (p->actor.mBsPcId==id) return ea(p);
    for (auto* q : {poe,other}) if (q->mBsPcId==id) return ea(q);
    return 0;
}
static unsigned queries=0,poses=0,sets=0,clipSteps=0,shape=0;
static float wall=1.e6f,plane=0;
static short yaw=0;
static void setShape(unsigned addr) { ++sets; shape=addr; }
static void pose(bpw_class* b) {
    b->mCoSphCenter.copy(b->actor.current.pos);
    b->mAtSphCenter.copy(b->actor.current.pos);
    b->mAtSphCenter.y-=50;
    ++poses;
}
static void playTest(unsigned m) {
    ++clipSteps;
    store<float>(m+0x9c,load<float>(m+0x9c)+t60::dt());
}
static void ground(fopAc_ac_c& a,dBgS_Acch& bg) {
    ++queries; bg.m_flags=0;
    if (a.current.pos.z>=wall) { a.current.pos.z=wall; bg.m_flags|=0x10; }
    if (a.current.pos.y<=plane) { a.current.pos.y=plane; bg.m_flags|=0x20; }
}
static void turn(unsigned addr,short target,int,int limit) {
    short current=load<short>(addr);
    int d=short(target-current);
    store<short>(addr,current+short(t60::dt()*std::clamp(d,-limit,limit)));
}
static void rot(cXyz* v,cXyz* out) {
    double a=yaw*3.141592653589793/32768.;
    out->set(v->z*std::sin(a),0,v->z*std::cos(a));
}
static void ccs_set(unsigned,unsigned obj,unsigned pos,const be<float>*) {
    at<dCcD_Sph>(obj)->mSph.mCenter.copy(*at<cXyz>(pos)); setShape(obj);
}
#define BpwHio(n) (*at<BpwHioBank>(0x44000))
#define bpwWindHalf(...) ((void)0)
#define maai_sub(...) ((void)0)
#define gouen_maai_sub(...) ((void)0)
#define BpwHD_cM_atan2s(y,x) short(std::atan2(y,x)*32768./3.141592653589793)
#define BpwHD_sqrtf(x) std::sqrt(x)
#define Bpw_sin(n) float(std::sin((n)*3.141592653589793/32768.))
#define BpwHD_fopAcM_searchActorAngleY(...) 8192
#define BpwHD_cLib_addCalcAngleS2_3 turn
#define BpwHD_mDoMtx_YrotS_2(m,y) (::yaw=(y))
#define BpwHD_mDoMtx_XrotM_2(...) ((void)0)
#define BpwHD_MtxPosition_2(v,o) rot((cXyz*)(v),(cXyz*)(o))
#define BpwHD_MtxPosition(v,o) rot((cXyz*)(v),at<cXyz>(o))
#define BpwHD_PSVECAdd_2(a,b,c) at<cXyz>(c)->set(at<cXyz>(a)->x+at<cXyz>(b)->x,at<cXyz>(a)->y+at<cXyz>(b)->y,at<cXyz>(a)->z+at<cXyz>(b)->z)
#define BpwHD_mDoExt_McaMorf_play(m,...) playTest(m)
#define BpwHD_cCcS_Set(m,o) setShape(o)
#define player_actor() 0x10000u
#define BG_check(b) ground((b)->actor,(b)->mAcch)
#define draw_SUB(b) pose(b)
#define kantera_draw_SUB(b) pose(b)
#define linchk_ct(...) ((void)0)
#define linchk_dt(...) ((void)0)
#define BpwHD_dBgS_LinChk_Set(...) ((void)0)
static bool crossLine(dBgS_LinChk* l) { l->mLin.mEnd.set(0,200,wall); return wall<1000; }
#define BpwHD_cBgS_LineCross(s,l) crossLine(l)
#define Pw_fopAcM_searchActorAngleY(...) 0
#define Pw_cLib_addCalcAngleS2 turn
#define Pw_dComIfGp_get() 0x10000u
#define Pw_mDoMtx_YrotS(m,y) (::yaw=(y))
#define Pw_mDoMtx_XrotM(...) ((void)0)
#define Pw_MtxPosition(v,o) rot(at<cXyz>(v),at<cXyz>(o))
#define Pw_BG_check(a) ground(*at<pw_class>(a),at<pw_class>(a)->mAcch)
#define Pw_mDoExt_McaMorf_play(m,...) playTest(m)
#define Pw_cM3dGCyl_SetC(...) ((void)0)
#define Pw_cM3dGCyl_SetH(...) ((void)0)
#define Pw_cM3dGCyl_SetR(...) ((void)0)
#define Pw_cCcS_Set(a,c) setShape(c)
static void pose(pw_class*) { ++poses; }
static int blows, curses, GOUEN_FIRE_HIT;
static constexpr int ACTION_DAMAGE=3,ACTION_BODY_DOWN_KARADA_TAORE=2;
static constexpr unsigned attack=0x52000;
#include "target.inc"
s32 body_atari_check(pw_class*);
void gmem_call(Cpu* c,uint32_t addr,int,int,int) {
    if (addr==0x0244E960) { c->r[3]=body_atari_check(at<pw_class>(c->r[3])); return; }
    if (addr==0x025162A4) { c->r[3]=at<dCcD_GObjInf>(c->r[3])->mObjTg.mRPrm&1; return; }
    if (addr==0x0251621C) { clearTarget(*at<dCcD_GObjInf>(c->r[3])); return; }
    assert(addr==0x02516094);
    at<dCcD_GObjInf>(c->r[3])->mObjAt.mRPrm &= ~1u;
}
extern "C" void decomp_lcall(Cpu*,u32,u32,uint64_t*) { std::abort(); }
#define BpwHD_dCcD_GObjInf_ChkTgHit(x) (gabi::at<dCcD_GObjInf>(x)->mObjTg.mRPrm&1)
#define BpwHD_dCcD_GObjInf_ChkAtHit(x) (at<dCcD_GObjInf>(x)->mObjAt.mRPrm&1)
#define BpwHD_dCcD_GObjInf_ClrTgHit(x) (at<dCcD_GObjInf>(x)->mObjTg.mRPrm &= ~1u)
#define BpwHD_dCcD_GObjInf_GetTgHitObj(x) (unsigned(::attack))
#define BpwHD_dCcD_GAtTgCoCommonBase_GetAc(...) player_actor()
#define BpwHD_dCcD_GStts_Move(...) ((void)0)
#define BpwHD_getGameInfo() 0x10000u
#define BpwHD_fopAcM_searchActorDistance(...) 999.f
#define bpwSpawnCurse(...) (++curses)
#define se_start_e(...) ((void)0)
#define se_start(...) ((void)0)
#define brk_init(...) ((void)0)
#define anm_init(...) ((void)0)
#define Pw_dCcD_GObjInf_ChkTgHit BpwHD_dCcD_GObjInf_ChkTgHit
#define Pw_dCcD_GObjInf_GetTgHitObj(x) ((x)==ea(&::other->mCyl) ? ::attack+0x400 : ::attack)
#define Pw_dCcD_GObjInf_ClrTgHit(x) clearTarget(*at<dCcD_GObjInf>(x))
#define Pw_dPa_followEcallBack_end(...) ((void)0)
static int deletions;
#define Pw_fopAcM_delete(a) (++deletions)
#define Pw_cLib_addCalc2(...) ((void)0)
#define Pw_dCcD_GStts_Move(...) ((void)0)
#define Pw_fopAcM_SearchByID(id,out) (store<unsigned>(out,search_by_id(id)),search_by_id(id)!=0)
#define Pw_cc_at_check(actor,info) (++blows,--gabi::at<pw_class>(actor)->health)
#define Pw_dDetect_c_chk_light(...) 0
#define Pw_cc_seStart(...) ((void)0)
#define Pw_dComIfGp_getReverb(...) 0
#define Pw_dPa_control_c_set(...) ((void)0)
#define Pw_enemy_fire_remove(...) ((void)0)
#define Pw_kantera_break(...) ((void)0)
#define Pw_anm_init(...) ((void)0)
#define Pw_Big_pow_down_check(x) Big_pow_down_check(gabi::at<pw_class>(x))
#define Pw_body_atari_check(x) body_atari_check(at<pw_class>(x))
static constexpr int ACTION_STATE_SEPARATE_BUNRI_DOUSA_EXECUTE=0x6f;
#define BpwHD_dSv_event_c_onEventBit(...) std::abort()
#define BpwHD_dLib_setNextStageBySclsNum(...) std::abort()
#define BpwHD_dComIfGp_getReverb(...) 0
#define BpwHD_mDoAud_seStart_3(...) std::abort()
#include "actions.inc"

static void reset(int type,int act,int state) {
    std::memset((void*)p,0,sizeof(*p));
    p->mType=type; p->mBodyAction=act; p->mActionState=state;
    p->actor.mBsPcId=177; p->mpMorf=0x41000;
    p->actor.current.pos.set(0,200,0); p->actor.speed.set(0,10,0);
    p->actor.gravity=-3; p->actor.speedF=20;
    p->mTargetSpeed=20; p->mSomeCountdownTimers[0]=23;
    p->mIsThrown=state==0x55;
    phase(false); wall=1e6f; sets=queries=poses=clipSteps=0;
}
static void hits(bool close) {
    auto* weapon=at<dCcD_GObjInf>(attack);
    reset(0,1,0x35);
    tags.clear();
    p->mAlpha=225;
    p->mBodyCoSph.mObjTg.mSPrm=1;
    if (close) { assert(daBPW_Execute(p)); phase(true); }
    const float before=p->actor.current.pos.z;
    const unsigned key=ea(&p->mBodyCoSph);
    // Read-only midpoint rays need no native target slot. A closing
    // native ray must leave its slot reusable after this read.
    --wwhd_t60_step_counter;
    fork60::jalhalla::illuminate(key,p->actor.mBsPcId);
    ++wwhd_t60_step_counter;
    weapon->mAtType=0x800000;
    p->mBodyCoSph.mObjTg.mRPrm=!close;
    assert(daBPW_Execute(p)==!close && p->mBodyAction==3 && p->mActionState==0x50 &&
           p->actor.current.pos.z==before && p->actor.speedF==0 && p->actor.speed.y==0 &&
           p->mAlpha==200 && p->mHitType==10 && !p->mBodyCoSph.mObjTg.mRPrm);
    tags.clear();
    reset(0,0,5);
    p->mAlpha=200;
    if (close) { assert(daBPW_Execute(p)); phase(true); }
    weapon->mAtType=0x100000;
    p->mBodyCoSph.mObjTg.mRPrm=1;
    assert(daBPW_Execute(p)==!close && p->mHitType==11 && p->mBodyAction==3 &&
           p->mActionState==0x50 && p->actor.speedF==0 && p->actor.speed.y==0 &&
           !p->mBodyCoSph.mObjTg.mRPrm);
    reset(1,0,3);
    if (close) { assert(daBPW_Execute(p)); phase(true); }
    weapon->mAtType=0x10000;
    p->mKanteraCoSph.mObjTg.mRPrm=1;
    assert(daBPW_Execute(p)==!close && p->mActionState==4 && p->actor.speedF==60 &&
           p->mHitType==8 && !p->mKanteraCoSph.mObjTg.mRPrm);
    reset(2,1,0x15);
    if (close) { assert(daBPW_Execute(p)); phase(true); }
    const float z=p->actor.current.pos.z;
    p->mDamageBallCoSph.mObjAt.mRPrm=1;
    assert(daBPW_Execute(p)==!close && p->actor.current.pos.z==z && p->actor.speedF==0);
    reset(0,4,0x6f);
    p->actor.mProcName=0xd3; p->actor.health=1;
    p->mSomeCountdownTimers[0]=4;
    weapon->mAtType=2;
    for (int i=0;i<3;++i) {
        phase(false);
        std::memset((void*)poe,0,sizeof(*poe));
        poe->mBsPcId=200+i; poe->mMode=91; poe->mBehaviorType=3;
        poe->mProcName=0xd4; p->mChildPoeIds[0]=poe->mBsPcId;
        poe->mJalhallaID=177; poe->mMaterialized=1;
        poe->mpMorf=0x42000; poe->health=1; poe->current.pos.y=150;
        if (i==2) p->mSomeCountdownTimers[0]=3;
        if (close) { assert(daPW_Execute(poe)); phase(true); }
        else { fork60::jalhalla::submitPoe(poe); phase(false); }
        int n=blows;
        poe->mCyl.mObjTg.mRPrm=1;
        assert(daPW_Execute(poe)==!close && blows==n+1 && !poe->mCyl.mObjTg.mRPrm);
        assert(!p->actor.health && poe->mKilledJalhalla==(i==0) && poe->mJalhallaHitDone==(i!=2));
        if (i==2) assert(poe->health==4);
        else {
            assert(poe->mMode==54 && poe->speedF==-36);
            if (!close) assert(poe->current.pos.z==-18);
        }
        assert(!fork60::jalhalla::readPoe(poe) && blows==n+1);
    }
}
static void setupSplit(int hp,int battle,int timer) {
    reset(0,4,0x6f);
    p->actor.mProcName=0xd3;
    p->actor.health=hp;
    p->mBattlePhase=battle;
    p->mSomeCountdownTimers[0]=timer;
    for (auto& id : p->mChildPoeIds) id=-1;
    int i=0;
    for (auto* q : {poe,other}) {
        std::memset((void*)q,0,sizeof(*q));
        q->mBsPcId=300+i;
        q->mProcName=0xd4;
        q->mJalhallaID=p->actor.mBsPcId;
        q->mMode=91; q->mBehaviorType=3; q->mMaterialized=1;
        q->mpMorf=0x48000+i*0x1000; q->health=1;
        q->current.pos.y=150; q->speedF=10;
        q->mCyl.mObjTg.mSPrm=1;
        p->mChildPoeIds[i]=q->mBsPcId;
        at<dCcD_GObjInf>(attack+0x400*i)->mAtType=2;
        fork60::jalhalla::submitPoe(q);
        ++i;
    }
    phase(false);
}
static void bossTurn() {
    assert(!daBPW_Execute(p));
    if (t60::tick30()) closeSplit(p);
}
static void splitTurn(int order) {
    auto* first=order&1 ? other : poe;
    auto* last=order&1 ? poe : other;
    if (order/2==0) bossTurn();
    daPW_Execute(first);
    if (order/2==1) bossTurn();
    daPW_Execute(last);
    if (order/2==2) bossTurn();
    // The extracted child prologue stops before closing registration.
    if (t60::tick30()) for (auto* q : {poe,other})
        closeCylinder(q,fork60::jalhalla::poeRead(q));
}
static void splitDeaths() {
    // Contact belongs to Move after the preceding actor pass. At timer
    // four both Moves are valid. The Move AFTER 4 -> 3 is already late.
    struct Case { int hp,battle,timer,remaining,state; };
    constexpr Case cases[]={
        {2,2,4,0,0x78}, {3,2,4,1,0x6f}, {6,1,4,4,0x71},
        {11,0,4,9,0x71}, {12,0,80,10,0x71}, {2,2,3,2,0x6f}, {2,2,1,2,0x71}
    };
    for (int order=0;order<6;++order) for (bool close : {false,true})
    for (bool pause : {false,true}) for (auto c : cases) {
        setupSplit(c.hp,c.battle,c.timer+!close);
        splitTurn(order);
        if (!close) { phase(true); splitTurn(order); }
        assert(p->mSomeCountdownTimers[0]==c.timer && p->mActionState==0x6f);
        assert(p->actor.health==c.hp && !poe->mJalhallaHitDone && !other->mJalhallaHitDone);
        int n=blows;
        poe->mCyl.mObjTg.mRPrm=1;
        other->mCyl.mObjTg.mRPrm=1;
        unsigned contact=fork60::hit_clock::stamp();
        if (pause) for (int i=0;i<4;++i) {
            phase(i%2 ? !close : close);
            fork60::hit_clock::finishStep(true);
            assert(fork60::hit_clock::stamp()==contact && p->actor.health==c.hp && blows==n);
        }
        phase(close);
        assert(fork60::hit_clock::stamp()==contact+1);
        splitTurn(order);
        assert(blows==n+2 && p->actor.health==c.remaining);
        assert(p->mSomeCountdownTimers[0]==c.timer-close);
        assert(p->mActionState==(close ? c.state : 0x6f));
        assert(!poe->mKilledJalhalla && other->mKilledJalhalla==(c.remaining==0));
        for (auto* q : {poe,other}) {
            assert(!q->mCyl.mObjTg.mRPrm && q->mJalhallaHitDone==(c.timer>3));
            assert(q->health==(c.timer>3 ? 0 : close && c.timer==1 ? 20 : 4));
            if (c.timer>3) {
                assert(q->mMode==54 && q->speedF==-36 && !(q->mCyl.mObjTg.mSPrm&1));
                // At close the native tail still owes the recoil half.
                if (close) assert(q->current.pos.z==5);
                assert(!Big_pow_down_check(q) && p->actor.health==c.remaining);
            }
        }
        if (!close) { phase(true); splitTurn(order); }
        assert(p->mSomeCountdownTimers[0]==c.timer-1 && p->mActionState==c.state);
        if (c.timer==1) assert(poe->health==20 && other->health==20);
        assert(blows==n+2 && p->actor.health==c.remaining);
        assert((p->mBodyCoSph.mObjCo.mSPrm&1)==(c.state==0x71));
        assert(!p->mIsReformed && p->mBattlePhase==c.battle);
    }
    for (int order=0;order<6;++order) for (bool close : {false,true}) {
        setupSplit(2,2,4);
        if (close) { splitTurn(order); phase(true); }
        at<dCcD_GObjInf>(attack)->mAtType=0x80000; // light arrow kills
        at<dCcD_GObjInf>(attack+0x400)->mAtType=0x100000; // ice freezes
        int n=blows;
        poe->mCyl.mObjTg.mRPrm=1; other->mCyl.mObjTg.mRPrm=1;
        splitTurn(order);
        assert(poe->mMode==60 && !poe->health && poe->mEnemyIce.mTimer==200);
        assert(other->health==1 && other->mEnemyIce.mState==1 && !other->mJalhallaHitDone);
        assert(!poe->mCyl.mObjTg.mRPrm && !other->mCyl.mObjTg.mRPrm && blows==n);
        assert(p->actor.health==1 && !poe->mKilledJalhalla && p->mActionState==0x6f);
    }
    // One death per half. The first reaches the phase threshold, the
    // second must still count before the parent hardens survivors.
    for (int order=0;order<6;++order) {
        setupSplit(6,1,4);
        poe->mCyl.mObjTg.mRPrm=1;
        splitTurn(order);
        assert(p->actor.health==5 && p->mActionState==0x6f);
        other->mCyl.mObjTg.mRPrm=1;
        phase(true); splitTurn(order);
        assert(p->actor.health==4 && p->mActionState==0x71 && other->mJalhallaHitDone);
    }
    setupSplit(2,2,5);
    splitTurn(0);
    phase(true);
    poe->mCyl.mObjTg.mRPrm=1; other->mCyl.mObjTg.mRPrm=1;
    poe->mBsPcId=900; // reused slot outside this split
    other->mJalhallaID=199;
    bossTurn();
    assert(p->actor.health==2 && poe->health==1 && other->health==1);
    poe->health=0;
    assert(Big_pow_down_check(poe)==1 && poe->health==4 && !poe->mJalhallaHitDone);
    setupSplit(2,2,5);
    poe->health=2;
    poe->mCyl.mObjTg.mRPrm=1;
    int n=blows;
    splitTurn(0);
    assert(blows==n+1 && poe->health==1 && p->actor.health==2);
    assert(!poe->mJalhallaHitDone && poe->speedF==-24);
    poe->mBsPcId=901;
    assert(!splitPoeHit(poe)); // old read marker cannot claim the replacement
    phase(true); p->mChildPoeIds[0]=901; poe->mCyl.mObjTg.mRPrm=1;
    splitTurn(0);
    assert(blows==n+1 && p->actor.health==2 && !poe->mCyl.mObjTg.mRPrm);
    phase(false); poe->mCyl.mObjTg.mRPrm=1;
    splitTurn(0);
    assert(blows==n+2 && p->actor.health==1 && poe->mJalhallaHitDone);
    setupSplit(2,2,4);
    n=blows;
    poe->mCyl.mObjTg.mRPrm=1;
    poe->mEnemyIce.mState=1;
    splitTurn(0);
    phase(true); poe->mEnemyIce.mState=0;
    splitTurn(0);
    assert(blows==n && !poe->mCyl.mObjTg.mRPrm && p->actor.health==2);
    setupSplit(2,2,4);
    p->mActionState=0x6e;
    poe->mCyl.mObjTg.mRPrm=1;
    splitTurn(0);
    assert(poe->health==4 && !poe->mJalhallaHitDone && p->actor.health==2);
}
static void landingHit() {
    for (bool firstHalf : {false,true}) for (bool finish : {false,true}) {
        setupSplit(2,2,5);
        poe->mMode=111;
        poe->mAcch.m_flags=0x20;
        auto& ctrl=pwViewmDoExt_McaMorf(poe->mpMorf)->mFrameCtrl;
        ctrl.mRate=1.f;
        ctrl.mState=finish;
        int n=blows;
        poe->mCyl.mObjTg.mRPrm=firstHalf;
        assert(daPW_Execute(poe));
        if (!firstHalf) poe->mCyl.mObjTg.mRPrm=1;
        phase(true);
        assert(!daPW_Execute(poe));
        land(poe);
        assert(poe->mMode==(finish ? 90 : 112));
        closeCylinder(poe,false);
        assert(blows==n && poe->health==1 && p->actor.health==2 && !poe->mJalhallaHitDone);
        assert(!poe->mCyl.mObjTg.mRPrm);
        clearTarget(poe->mCyl);
        poe->mCyl.mObjTg.mRPrm=1; // first eligible Move after landing
        phase(false);
        assert(daPW_Execute(poe) && blows==n+1 && poe->mJalhallaHitDone && p->actor.health==1);
    }
    // Original execution still runs its post-action reader.
    setupSplit(2,2,5);
    phase(true); mode=0; poe->mMode=111; poe->mAcch.m_flags=0x20;
    poe->mCyl.mObjTg.mRPrm=1;
    land(poe); closeCylinder(poe,false);
    assert(!poe->health && p->actor.health==1);
    mode=1;
}
static void effectGuard() {
    for (bool close : {false,true}) for (bool stale : {false,true}) {
        setupSplit(2,2,20);
        auto& c=poe->mCyl;
        poe->health=4;
        if (close) { assert(daPW_Execute(poe)); phase(true); }
        if (stale) { poe->mBsPcId=710; p->mChildPoeIds[0]=710; }
        c.mGObjTg.mEffCounter=5;
        c.mObjTg.mHitObj=attack; c.mObjTg.mRPrm=1;
        c.mGObjTg.mRPrm=3; c.mGObjTg.mApid=55;
        int n=blows;
        unsigned remaining=5;
        for (int turn=0;turn<12;++turn) {
            if (turn) phase(!t60::tick30());
            sets=0;
            daPW_Execute(poe);
            if (t60::tick30()) closeCylinder(poe,fork60::jalhalla::poeRead(poe));
            assert(sets==1 && shape==ea(&c) && (c.mObjTg.mSPrm&1));
            assert(!c.mObjTg.mRPrm && !c.mObjTg.mHitObj && !c.mGObjTg.mRPrm &&
                   c.mGObjTg.mApid==0xffffffffu);
            assert(c.mGObjTg.mEffCounter==remaining);
            clearTarget(c); // ClrTgHitInf dispatches once per registered target
            if (t60::tick30() && remaining) --remaining;
            assert(c.mGObjTg.mEffCounter==remaining && blows==n+!stale);
            assert(poe->health==4-!stale && p->actor.health==2);
        }
    }
}
static void survivors() {
    for (int order=0;order<6;++order) for (int slot : {1,14}) {
        setupSplit(2,2,4);
        p->mChildPoeIds[1]=-1;
        p->mChildPoeIds[slot]=other->mBsPcId;
        poe->mCyl.mObjTg.mRPrm=1;
        splitTurn(order);
        assert(!poe->health && p->actor.health==1 && other->health==1);
        for (int tick=0;tick<4;++tick) {
            phase(true); bossTurn();
            if (tick!=3) {
                assert(other->health==1 && p->mActionState==0x6f);
                phase(false); bossTurn();
            }
        }
        assert(p->mActionState==0x71 && other->health==20 && !poe->health);
        assert(p->mChildPoeIds[slot]==other->mBsPcId && p->mChildPoeIds[0]==poe->mBsPcId);
        p->mActionState=0x72; p->actor.scale.x=.9f;
        reform(p);
        assert(!p->mIsReformed && !other->actor_status);
        p->actor.scale.x=1.f;
        reform(p);
        assert(p->mIsReformed && other->actor_status==0x4000 && !poe->actor_status);
        assert(p->mSomeCountdownTimers[1]==300 && !p->mPoeCount);
        poe->mMode=55;
        assert(!Big_pow_gattai_check(poe) && poe->mMode==55);
        assert(Big_pow_gattai_check(other) && other->mMode==170 && other->mAction==PW_ACTION_BIG_DEMO);
    }
    // Two survivors with gaps at the front and between them. Both have
    // to finish the merge animation before the parent's gather countdown.
    setupSplit(2,2,1);
    p->mChildPoeIds[0]=-1; p->mChildPoeIds[1]=-1;
    p->mChildPoeIds[4]=poe->mBsPcId; p->mChildPoeIds[14]=other->mBsPcId;
    phase(true); bossTurn();
    assert(poe->health==20 && other->health==20);
    p->mActionState=0x72; p->actor.scale.x=1.f; reform(p);
    assert(poe->actor_status==0x4000 && other->actor_status==0x4000);
    int merged=0;
    for (auto* q : {other,poe}) {
        assert(Big_pow_gattai_check(q));
        q->mMode=172;
        auto& ctrl=pwViewmDoExt_McaMorf(q->mpMorf)->mFrameCtrl;
        ctrl.mRate=1.f; ctrl.mState=0;
        finishMerge(q);
        assert(p->mPoeCount==merged && !p->mPoeMerged && deletions==merged);
        ctrl.mState=1;
        finishMerge(q);
        ++merged;
        assert(p->mPoeCount==merged && p->mPoeMerged && deletions==merged);
        reform(p);
        assert(!p->mPoeMerged && p->mActionState==(merged==1 ? 0x72 : 0x73));
    }
    assert(p->mSomeCountdownTimers[0]==30);
    for (int invalid=0;invalid<4;++invalid) {
        setupSplit(1,2,1);
        p->mChildPoeIds[0]=-1;
        if (invalid==0) other->mJalhallaID=42;
        if (invalid==1) other->mBsPcId=513;
        if (invalid==2) other->mBehaviorType=4;
        if (invalid==3) other->mProcName=0xd3;
        phase(true); bossTurn(); p->actor.scale.x=1.f; reform(p);
        assert(other->health==1 && !other->actor_status);
    }
    setupSplit(1,2,1); phase(true); mode=0;
    bossTurn(); p->actor.scale.x=1.f; reform(p);
    assert(poe->health==20 && poe->actor_status==0x4000 && other->health==1 && !other->actor_status);
    mode=1;
}
int main() {
    SetErrorMode(3);
    assert(VirtualAlloc(PPC_MEM_BASE,0x100000,0x3000,4)==PPC_MEM_BASE);
    Cpu cpu{}; gabi::cpu=&cpu; cpu.r[1]=0xfff00;
    for (int test : {0x55,0x5b,101}) {
        reset(0,3,test);
        auto& a=p->actor;
        assert(daBPW_Execute(p)==1 && sets==2 && poses==1 && clipSteps==1 && queries==1);
        assert(a.current.pos.y==203.875f && a.speed.y==8.5f && a.current.pos.z==10);
        assert(p->mBodyAtSph.mSph.mCenter.y==153.875f && p->mSomeCountdownTimers[0]==23);
        phase(true);
        auto* leg=sandStep::Pair::take<BpwStep>(&a);
        assert(leg); leg->resume(a);
        leg->clip.decision(p->mpMorf);
        auto f=load<float>(0x4109c);
        t60_set_dt(1);
        leg->clip.play(p->mpMorf,[&]{playTest(p->mpMorf);});
        assert(load<float>(0x4109c)==f+1 && t60::dt()==1);
        a.speed.set(0,a.speed.y-3,20);
        sandStep::Motion::finish(leg,a,[&]{
            assert(a.current.pos.y==203.875f);
            a.current.pos.y+=a.speed.y;
            a.current.pos.z+=a.speed.z;
        });
        assert(a.current.pos.y==207 && a.current.pos.z==20 && a.speed.y==7);
    }
    reset(0,3,0x55); wall=9;
    p->mBodyAtSph.mObjAt.mRPrm=1;
    assert(daBPW_Execute(p) && sets==1 && p->actor.current.pos.z==9);
    assert(p->mBodyAtSph.mObjAt.mRPrm==1);
    phase(true);
    assert(!daBPW_Execute(p) && p->actor.current.pos.z==9);
    reset(0,3,0x55); p->mAcchCir.m_flags=2;
    assert(daBPW_Execute(p) && !queries && p->actor.current.pos.z==0);
    reset(0,3,100);
    assert(daBPW_Execute(p) && p->actor.current.pos.z==2.5f && p->actor.current.pos.y==233.875f);
    reset(2,1,0x15); p->actor.current.pos.y=1; p->actor.speed.y=-5;
    assert(daBPW_Execute(p) && p->actor.current.pos.y==0 && !sets && p->actor.speed.y==0);
    phase(true); assert(!daBPW_Execute(p) && p->actor.speed.y==0 && (p->mAcch.m_flags&0x20));
    reset(0,1,0x28); p->mTurnStep=2048;
    assert(daBPW_Execute(p) && p->actor.current.angle.y==1024);
    assert(std::abs(p->actor.current.pos.x-9.5*std::sin(3.141592653589793/16.))<1.e-6);
    reset(1,0,3); assert(daBPW_Execute(p) && sets==1 && queries==1);
    assert(p->mKanteraCoSph.mSph.mCenter.y==203.875f);
    reset(2,1,0x15); assert(daBPW_Execute(p) && sets==1 && queries==1);
    assert(p->mDamageBallCoSph.mSph.mCenter.z==10);
    reset(2,0,11); wall=100; p->mFlameBallPos.set(0,200,0);
    assert(daBPW_Execute(p) && sets==1);
    // 0.15f times 100 rounds to the next binary32 above 15.
    assert(p->mDamageBallCoSph.mSph.mCenter.z==std::nextafter(15.f,16.f));
    reset(0,4,0x6f); assert(!daBPW_Execute(p) && !sets && !queries);
    reset(0,3,0x55); mode=0; assert(!daBPW_Execute(p) && !sets); mode=2;
    assert(!daBPW_Execute(p) && !sets); mode=1;
    reset(0,3,0x55);
    poe->mBehaviorType=3; poe->mJalhallaID=177; poe->mBsPcId=17;
    poe->mpMorf=0x42000; poe->mMode=111; poe->mNoTurn=1;
    poe->current.pos.set(0,150,0); poe->gravity=-2; poe->speed.y=45; poe->speedF=10;
    assert(daPW_Execute(poe) && queries==1 && sets==1 && shape==ea(&poe->mCyl));
    assert(poe->current.pos.y==171.75f && poe->speed.y==44 && poe->current.pos.z==5);
    phase(true); assert(!daPW_Execute(poe));
    phase(false); poe->mCyl.mObjTg.mRPrm=1; sets=0;
    assert(daPW_Execute(poe) && !sets && poe->mCyl.mObjTg.mRPrm==1);
    phase(true); poe->mBsPcId=18;
    assert(!sandStep::Pair::take<sandStep::Motion>(poe));
    phase(false); poe->mBehaviorType=4; assert(!daPW_Execute(poe));
    phase(true); sandStep::encounter();
    phase(false); assert(sandStep::hookPair(0x48000));
    phase(true); assert(sandStep::hookPair(0x48000) && !sandStep::hookPair(0x49000));
    phase(false); assert(!sandStep::hookPair(0x48000));
    hits(false); hits(true);
    phase(false); poe->mMode=111; poe->speed.y=-4; poe->gravity=-2;
    poe->current.pos.y=1; poe->mAcch.m_flags=0;
    assert(daPW_Execute(poe) && poe->current.pos.y==0 && poe->speed.y==0 && !poe->speedF);
    phase(true); assert(!daPW_Execute(poe) && poe->current.pos.y==0);
    reset(0,0,5); p->mAlpha=200; p->mBodyAtSph.mObjAt.mRPrm=1;
    assert(daBPW_Execute(p) && p->mSomeCountdownTimers[3]==20 && !curses &&
           (at<daPy_py_c>(player_actor())->mNoResetFlg1&0x100));
    phase(true); assert(!daBPW_Execute(p) && curses==1);
    reset(2,0,11); p->mDamageBallCoSph.mObjAt.mRPrm=1;
    assert(daBPW_Execute(p) && GOUEN_FIRE_HIT && !p->mDamageBallCoSph.mObjAt.mRPrm);
    splitDeaths();
    landingHit();
    effectGuard();
    survivors();
    std::puts("PASS hybrid_sand_physics");
}
