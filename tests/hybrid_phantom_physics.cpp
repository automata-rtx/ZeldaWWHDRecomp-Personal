// Execute isolated game branches with guest layouts. Only called services are synthetic.
#ifdef TEST_PUPPET
#include "d/actor/d_a_bgn.h"
#include "d/actor/d_a_bgn_hybrid.h"
#elif TEST_RECOIL
#include "d/actor/d_a_fganon.h"
#include "d/actor/d_a_fganon_t60.h"
#elif TEST_ATT
#include "d/actor/d_a_att.h"
#elif TEST_SPIDER
#include "d/actor/d_a_bgn2.h"
#include "d/actor/d_a_bgn2_t60.h"
#elif TEST_SNAKE
#include "d/actor/d_a_bgn3.h"
#include "d/actor/d_a_bgn3_t60.h"
#else
#include "d/actor/d_a_fgmahou.h"
#include "d/actor/d_a_fgmahou_t60.h"
#endif
#include "d/actor/d_a_phantom_hybrid.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace gabi;
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
void gmem_stack_fresh(u32 a,u32 n,u32) { std::memset(PPC_MEM_BASE+a,0,n); }
void ppc_trap(Cpu*, uint32_t) { std::abort(); }
unsigned mode=1;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
unsigned wwhd_t60_steps=2, wwhd_t60_first=1, wwhd_t60_tick30=0, wwhd_t60_step_counter=12;
float wwhd_t60_dt=.5f;
static std::unordered_map<unsigned,unsigned> tags;
void wwhd_t60_latch_set(unsigned key,unsigned value) { tags[key]=value; }
int wwhd_t60_latch_pending(unsigned key,unsigned value) {
    auto it=tags.find(key);
    if (it==tags.end()) return 0;
    if (it->second==value) return 1;
    tags.erase(it);
    return 0;
}
#define CHECK(e) do { if (!(e)) { std::fprintf(stderr,"failure at %d %s\n",__LINE__,#e); std::exit(1); } } while(0)
void phase(bool close) {
    ++wwhd_t60_step_counter;
    wwhd_t60_tick30=close;
    wwhd_t60_first=!close;
}
extern "C" void wwhd_t60_whole_picture(u32) { std::abort(); }
extern "C" void wwhd_t60py_swap_begin() {}
extern "C" void wwhd_t60py_swap_end() {}
extern "C" int wwhd_t60_pic_on() { return 1; }
extern "C" void wwhd_t60_pic_record(u32,const void*,int,const float*,void(*)(u32,const void*,const float*,int),
                                    void(*)(u32,const void*,float*)) {}
extern "C" void decomp_lcall(Cpu*,u32,u32,uint64_t*) { std::abort(); }

void gmem_call(Cpu* c,u32 addr,int,int,int) {
    auto x=c->r[3], y=c->r[4];
    switch(addr) {
    case 0x02018D40: case 0x020182E0: at<cXyz>(x)->copy(*at<cXyz>(y)); break;
    case 0x020184DC: case 0x02018C8C: break;
    case 0x025162A4: c->r[3]=at<dCcD_GObjInf>(x)->mObjTg.mRPrm&1; break;
    default: std::fprintf(stderr,"service %x",addr); std::exit(1);
    }
}
#define mDoAud_seStart(...) ((void)0)
#define cMtx_YrotS(...) ((void)0)
#define MtxPosition(p,q) (q)->set(*(p))
#undef REG0_F
#undef REG0_S
#define REG0_F(i) 0.f
#define REG0_S(i) 0
#define std_sqrtf(f) std::sqrt(f)
#ifdef TEST_ATT
static auto* boss=at<bgn_att_view_c>(0x20000);
static auto* proxy=at<att_class>(0x40000);
static auto& non_pos=*at<cXyz>(0x42000);
static int sets;
#define fpcM_Search(...) boss
template<class T> void submit(T* obj) {
    CHECK(t60::dt()==.5f);
    obj->mObjTg.mRPrm=0;
    ++sets;
}
#define dComIfG_Ccsp_Set(obj) submit(obj)
#include "att.inc"
void run() {
    proxy->mStringNo=101;
    for (int i=0;i<6;i++) {
        phase(i%2);
        proxy->current.pos.set(i,2,3);
        daAtt_Execute(proxy);
        CHECK(proxy->mSph.mSph.mCenter.x==i && sets==i+1 && proxy->eyePos.x==i);
    }
    proxy->mStringNo=100;
    daAtt_Execute(proxy);
    CHECK(sets==6);
    for (bool hitPhase : {true,false}) {
        tags.clear();
        proxy->mStringNo=0;
        proxy->mHitWaitTimer=0;
        boss->mMove[0].mCut=0;
        boss->mMove[0].mHitPoints=2;
        for (int t=-1;t<=20;t++) {
            phase(hitPhase != (t%2!=0));
            boss->mHimoTopPos[0].set(100+t,15,0);
            proxy->mSph.mObjTg.mRPrm=1;
            proxy->mCyl.mObjTg.mRPrm=1;
            daAtt_Execute(proxy);
            CHECK(boss->mMove[0].mHitPoints==(t<0?2:t<20?1:0));
            CHECK(proxy->current.pos.x==100+t);
            CHECK(bool(boss->mMove[0].mCut)==(t==20));
        }
        boss->mMove[0].mCut=0;
        boss->mMove[0].mHitPoints=2;
        proxy->mHitWaitTimer=0;
        phase(false);
        daAtt_Execute(proxy);
        boss->mBsPcId+=1;
        phase(true);
        proxy->mSph.mObjTg.mRPrm=1;
        daAtt_Execute(proxy);
        CHECK(boss->mMove[0].mHitPoints==2);
    }
}
#elif TEST_SPIDER
static unsigned type, shocks;
#define GetTgHitObj() mStts.get()
#define GetTgHitPosP() mStts.get() ? nullptr : at<cXyz>(0x7000)
#define at_power_check(info) (info)->mResultingAttackType=type
#define dComIfGp_get()
#define bgn2_setPauseTimer(...)
#define dComIfGp_particle_set(...) nullptr
#define fopAcM_searchPlayerAngleY(...) 0
#define dKy_SordFlush_set(...)
#define bgn2_StartShock(...) ++shocks
#define def_se_set(...)
#define bgn2_clearPhaseChange()
#define mDoAud_bgmStop_l(...)
#define mDoAud_monsSeStart(...)
#define JPABaseEmitter_setGlobalScale(...)
#define JPABaseEmitter_becomeInvalidEmitter(...)
#include "spider.inc"
void run() {
    auto* a=at<bgn2_class>(0x10000);
    a->mAction=1;
    for (int z : {0,1476,1477}) {
        a->speedF=24;
        a->mMovePos.set(0,0,z);
        for (int t=1;t<=2;t++) {
            phase(t==2);
            CHECK(bool(spiderStride(a))==(z>1476));
            CHECK(a->mMovePos.z==z+(z>1476?0:12*t));
        }
    }
    phase(false);
    a->mMovePos.set(0,0,0);
    a->speedF=16;
    spiderStride(a);
    phase(true);
    a->mMovePos.z=40;
    spiderStride(a);
    CHECK(a->mMovePos.z==48);
    a->mHeadSph.mObjTg.mRPrm=a->mCoreSph.mObjTg.mRPrm=1;
    for (bool close : {true,false}) for (unsigned hit : {9,2,1}) {
        phase(close);
        type=hit;
        shocks=0;
        a->health=3;
        a->mDamageTimer=0;
        damage_check(a);
        phase(!close);
        damage_check(a);
        CHECK(a->health==(hit==1?2:3) && a->mAction==(hit==1?5:4));
        CHECK(a->mDamageTimer==20 && shocks==(hit!=1));
    }
}
#elif TEST_SNAKE
#define PSVECAdd(...) std::abort()
#include "snake.inc"
void run() {
    auto* a=at<bgn3_class>(0x10000);
    auto& path=bgn3_t60::paths[ea(a)];
    a->current.pos.set(0,50,-20);
    a->speed.set(0,30,0);
    for (int frame=0;frame<16;frame++) {
        phase(false);
        path.open(a);
        a->speedF=4*(frame+1);
        for (int i=1;i<=2;i++) {
            if (i==2) phase(true);
            pos_move(ea(a));
            const double t=frame+i*.5;
            CHECK(a->current.pos.z==-20+2*t*(t+1));
            CHECK(a->current.pos.y==50+30*t-2.5*t*(t-1));
            CHECK(a->speed.z==4*t && a->speed.y==30-5*t);
        }
    }
}
#elif TEST_RECOIL
void run() {
    auto* a=at<fganon_class>(0x10000);
    fganon_t60::Motion motion{};
    for (float start : {80.f, 7.f, 2.f}) {
        a->mKnockbackDist=start;
        float x=0, expected=0;
        for (float v=start;v>0;v-=7.f) {
            phase(false);
            motion.open(a);
            x+=motion.kick(a,a->mKnockbackDist);
            CHECK(x==expected+.5f*v && a->mKnockbackDist>0);
            phase(true);
            x+=motion.kick(a,a->mKnockbackDist);
            expected+=v;
            CHECK(x==expected && a->mKnockbackDist==std::max(0.f,v-7.f));
        }
    }
}
#else
#define cXyz_mi(a,b,c) (b)->set(float((a)->x)-(c)->x,float((a)->y)-(c)->y,float((a)->z)-(c)->z)
#define PSVECSquareMag(v) ((v)->x*(v)->x+(v)->y*(v)->y+(v)->z*(v)->z)
#define dComIfGp_getPlayer(i) at<fopAc_ac_c>(0x40000)
#define fopAcM_searchPlayerAngleY(...) 0
#ifdef TEST_PUPPET
static int shocks;
#define bgn_copy_pos(d,s) (d)->copy(*(s))
#define OnAtSetBit(s) (s)->mObjAt.mSPrm=1
#define bgn_strings_wave(...)
#define bgn_shock(...) ++shocks
#define attack_eff_set(...)
#define cLib_addCalc2(...)
#define cLib_addCalcAngleS2(...)
#include "puppet.inc"
void run() {
    auto* a=at<bgn_class>(0x10000);
    for (bool close : {true,false}) {
        a->mMode=3;
        a->mBodyOffset.y=-900;
        a->speed.y=-40;
        shocks=0;
        for (int step=1;step<=6;step++) {
            phase(close==(step%2==0));
            body_attack(a);
            const double t=.5*step;
            if (step<=4) {
                CHECK(a->mBodyOffset.y==-900-40*t-5*t*(t-1));
                CHECK(a->speed.y==-40-10*t);
            }
            if (step==5) CHECK(a->mBodyOffset.y==-1000 && a->speed.y==26 && a->mMode==4);
            CHECK(shocks==(step>=5) && a->mBodyAtSph.mObjAt.mSPrm==1);
        }
    }
}
#else
static int sets, rng;
static auto* owner=at<fopAc_ac_c>(0x50000);
#define Move() m_apid=0
#define ChkAtHit() mObjAt.mRPrm
#define ChkTgHit() mObjTg.mRPrm
#define fpcM_Search(...) owner
#define dComIfG_Ccsp_Set(obj) do { ++sets; (obj)->mObjTg.mRPrm=0; } while(0)
#define dComIfGp_particle_set(...) nullptr
#define fgmahouGetAtHitObj(...) static_cast<dCcD_GObjInf*>(nullptr)
#define fpcNm_HD_A8 0xa8
#define fopAcM_seStartCurrent(...)
#define fopAcM_seStartCurrent_nn(...)
#define JPABaseEmitter_setGlobalRTMatrix(...)
#define fopAcM_delete(...)
#define fopAcM_searchPlayerDistance(...) 0
#define REG6_S(i) 0
#define REG6_F(i) 0.f
#define REG8_S(i) 0
#define CrrPos(...) m_flags=0
#define PSVECAdd(...) std::abort()
#define cM_rndFX(...) (++rng,0.f)
#define cM_rndF(...) 0.f
#define angXd(i) 0
#define spdd(i) 0.f
#define cM_atan2s(y,x) ((y)>0 ? 4096 : 0)
#define cM_ssin(a) 0.f
#define cMtx_XrotM(...)
#define cLib_addCalcAngleS2(p,v,s,limit) *(p)=short(*(p)+((v)>0 ? t60::dt()*(limit) : 0))
#undef MtxPosition
#define MtxPosition(p,q) (q)->set(0,0,(i_this->shape_angle.y<0?-1:1)*float((p)->z))
#include "volley.inc"
void run() {
    auto* a=at<fgmahou_class>(0x10000);
    a->mState=1;
    a->speedF=40;
    a->speed.z=40;
    a->mTargetPos.set(1000,0,1000);
    for (int i=0;i<4;i++) {
        phase(i%2);
        if (i==2) a->mTgSph.mObjTg.mRPrm=1;
        move(a);
        CHECK(sets==2*(i+1));
        CHECK(a->mAtSph.mSph.mCenter.z==a->current.pos.z);
        CHECK(a->mTgSph.mSph.mCenter.z==a->current.pos.z);
        CHECK(a->current.pos.z==(i<2?(i+1)*20:(3-i)*20));
        CHECK(rng==(i==3));
        if (i<2) CHECK(a->home.angle.y==(i+1)*640);
        else CHECK(a->mState==6 && a->speed.z==-40);
    }
    a->mAtSph.mObjAt.mRPrm=1;
    phase(false);
    move(a);
    CHECK(sets==8 && a->mDeleteTimer==50);
    fgmahou_t60::Arc arc{};
    for (int interrupt : {0,1,2}) {
        phase(false);
        a->current.pos.set(20,10,0);
        a->speed.set(-40,0,0);
        arc.velocity.read(a->speed);
        a->speed.set(0,40,0);
        fgmahou_t60::advance(a,arc,false,false);
        CHECK(a->current.pos.x==15 && a->current.pos.y==25 && a->speed.y==20);
        phase(true);
        if (interrupt==1) a->current.pos.y=40;
        a->speed.set(0,40,0);
        fgmahou_t60::advance(a,arc,true,interrupt==2);
        CHECK(a->current.pos.x==(interrupt?15:20));
        CHECK(a->current.pos.y==(interrupt==1?60:interrupt==2?45:50));
    }
}
#endif
#endif
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
int main() {
    SetErrorMode(3);
    CHECK(VirtualAlloc(PPC_MEM_BASE,0x80000,0x3000,4)==PPC_MEM_BASE);
    Cpu cpu{}; gabi::cpu=&cpu; cpu.r[1]=0x80000;
    run();
}
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
