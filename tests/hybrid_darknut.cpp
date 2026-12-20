// Offline guest layouts. Use the production contact ledger and actor branches.
#include "d/d_cc_s.h"
#include "d/actor/d_a_tn.h"
#include "d/actor/fork_enemy_attack.h"
#include "d/fork_contact_server.h"
#include "hybrid_checks.h"
#include <cstdlib>
#include <cstring>
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*,size_t,unsigned long,unsigned long);
extern "C" __declspec(dllimport) unsigned __stdcall SetErrorMode(unsigned);
void ppc_trap(Cpu*,u32) { std::abort(); }
void gmem_stack_fresh(u32 p,u32 n,u32){std::memset(PPC_MEM_BASE+p,0,n);}
unsigned wwhd_t60_steps=2,wwhd_t60_first,wwhd_t60_tick30,wwhd_t60_step_counter=20,wwhd_fork_hit_stop_steps;
float wwhd_t60_dt=.5f;
static unsigned mode=1,paused;
extern "C" unsigned wwhd_fork_hybrid(){return mode;}
extern "C" int wwhd_t60_held(unsigned id){return id==paused;}
static bool pending;
static unsigned mark;
extern "C" void wwhd_t60_latch_set(unsigned key,unsigned step){
    if(step==wwhd_t60_step_counter)mark=key;
}
static bool bk_t60_first(){return wwhd_t60_first;}
static bool bk_t60_pending(void*){return pending;}
static void bk_t60_mark_set(void*){if(wwhd_t60_first) pending=true;}
static auto* tn=gabi::at<tn_class>(0x10000);
static auto* cc=gabi::at<dCcS>(0x1000);
static auto* linkBody=gabi::at<dCcD_Cyl>(0x9000);
static auto* linkStatus=gabi::at<dCcD_Stts>(0x9800);
using Ranks=unsigned char[11][11];
static auto& ranks=*gabi::at<Ranks>(0x8000);
static int nativeSets,massSets,guards,finishes;
namespace stub {
void sphereSetCenter(void*,cXyz* p){tn->mWeponSph.mSph.mCenter.copy(*p);}
void sphereSetRadius(void*,float r){tn->mWeponSph.mSph.mRadius=r;}
bool checkAttackHit(dCcD_Sph* s){return s->mObjAt.mRPrm&1;}
void cMtx_YrotM(void*,s16){}
void cMtx_YrotS(void*,s16){}
void cylinderSetCenter(void*,cXyz* p){tn->mCoCyl.mCyl.mCenter.copy(*p);}
void setCollision(void*,void*){++nativeSets;}
void setCollisionMass(void*,void*,int){++massSets;}
bool checkTargetHit(void* p){return gabi::at<dCcD_GObjInf>(gabi::ea(p))->mObjTg.mRPrm&1;}
u32 getTargetHitObject(void*){return 0x20000;}
void def_se_set(tn_class*,void*,int){++guards;}
}
static void position(cXyz* v,cXyz* p){p->set(0,0,tn->current.pos.z+v->z);}
#define tn_abi stub
#define MtxPosition position
#define MtxTrans(...) ((void)0)
#define calc_mtx() nullptr
#define dComIfGp_get() cc
#undef REG_F
#undef REG0_S
#define REG_F(...) 0.f
#define REG0_S(...) 0
#define tn_updateMovementTarget(...) std::abort()
#define tn_finishMovement(...) (++finishes)
#include "darknut.inc"

namespace fc=fork60::contact;
static void phase(bool close){
    ++wwhd_t60_step_counter;
    wwhd_t60_tick30=close;wwhd_t60_first=!close;
}
static unsigned status(){return gabi::ea(&tn->mDamageReaction.mStts);}
static void setup(int gear){
    mode=1;paused=0;pending=false;
    nativeSets=massSets=guards=finishes=0;
    wwhd_t60_step_counter+=6;phase(false);
    std::memset(static_cast<void*>(tn),0,sizeof(*tn));
    tn->mBsPcId=101;tn->mBehaviorType=BEHAVIOR_MINIBOSS;tn->mEquipmentType=gear;
    tn->mDamageReaction.mAction=ACTION_FIGHT;
    tn->current.pos.z=62;
    auto* st=gabi::at<dCcD_Stts>(status());
    st->mp_actor=tn;st->m_apid=101;st->m_weight=200;
    tn->mCoCyl.mStts=st;tn->mCoCyl.mObjCo.mSPrm=0x75;
    tn->mCoCyl.mCyl.mRadius=80;tn->mCoCyl.mCyl.mHeight=180;
    linkStatus->mp_actor=gabi::at<fopAc_ac_c>(0x18000);
    linkStatus->m_apid=102;linkStatus->mp_actor->mBsPcId=102;linkStatus->m_weight=120;
    linkBody->mStts=linkStatus;linkBody->mObjCo.mSPrm=0x73;
    linkBody->mCyl.mRadius=25;linkBody->mCyl.mHeight=100;
    cc->mObjCount=0;cc->mObjCoCount=0;
}
// Normalizing the 97-unit axis costs one float step toward zero.
static bool shareMatches(float got,float want){
    return got==want || (want!=0 && got==__builtin_nextafterf(want,0.f));
}
static void bodies(int gear,int control){
    setup(gear);
    if(control==1) tn->mDemoMode=1;
    if(control==2) paused=102;
    if(control==3) tn->mCoCyl.mObjCo.mSPrm=0x74;
    if(control==4) tn->current.pos.z=70; // tangent
    if(control==5) tn->mDamageReaction.mMode=-100;
    if(control==6) tn->mEnemyIce.mFreezeDuration=1;
    if(control==7) tn->mCoCyl.mObjCo.mSPrm=0x65; // excludes Link group
    if(control==8) tn->mDamageReaction.mAction=ACTION_D_DOZOU;
    if(control==9){
        tn->mHeadSph.mStts=tn->mCoCyl.mStts;
        tn->mHeadSph.mObjTg.mRPrm=1;
        cc->mpObj[0]=&tn->mHeadSph;cc->mObjCount=1;
    }
    auto link=gabi::ea(linkStatus);
    fc::extra(status(),0,0);
    publish(tn);
    if(control!=10){
        fc::extra(link,0,0);
        fc::body(fc::Link,linkBody,linkStatus,&linkBody->mCyl.mCenter);
        cc->mpObjCo[0]=linkBody;cc->mObjCoCount=1;
    }
    fc::solve(cc,ranks);
    auto* b=fc::server->find(status());
    hybridCheck("darknut-registration",b && b->kind==fc::Darknut && b->plantReader() &&
        !nativeSets && massSets==1,"gear=%d control=%d",gear,control);
    if(control==11) tn->mBsPcId=103;
    phase(true);
    float whole[3]={};
    auto first=fc::extra(status(),0,0,whole);
    auto other=fc::extra(link,0,0);
    // Independent overlap 80+25-(62+35)=8. Rank shares 25/75, split equally.
    float share=control==0 ? 1.f : 0.f;
    hybridCheck("darknut-push",shareMatches(first.z,share) && shareMatches(other.z,-3*share) && whole[2]==first.z &&
        first.x==0 && other.x==0,"gear=%d control=%d z=%.10g other=%.10g",gear,control,first.z,other.z);
    tn_t60_co_restore(tn);publish(tn);
    hybridCheck("darknut-close",nativeSets==1 && massSets==2 && !fc::extra(status(),0,0).z,
        "native or duplicate");
    if(!control){
        fc::XZ a{0,1},d{0,-3};
        fc::capture(&tn->mCoCyl,linkBody,a,d);
        hybridCheck("darknut-credit",__builtin_fabsf(a.z)<=0x1p-24f && __builtin_fabsf(d.z)<=0x1p-22f,"paid twice %.10g %.10g",a.z,d.z);
    }
    fc::close(); phase(false);
    hybridCheck("darknut-tail",fc::extra(link,0,0).z==other.z && fc::extra(status(),0,0).z==first.z,
        "gear=%d control=%d",gear,control);
}
static void airborne(){
    for(int i=0;i<4;++i){
        setup(4);
        mark=0;
        auto& dr=tn->mDamageReaction;
        dr.mMode=-100;dr.mKnockbackSpeed=i==1?40:41;
        dr.mAcch.m_flags=i==2?0x20:0;
        dr.mJntPos[12].z=46;
        tn->speed.y=i==3?-50:-51;
        tn->mWeponSph.mObjAt.mRPrm=1;
        const bool active=i==0 || i==3;
        hybridCheck("darknut-air",tn_processAirborneAttack(tn,0) && nativeSets==int(active) &&
            massSets==int(active) && mark==(active?gabi::ea(&tn->mWeponSph)+5:0) &&
            (!active || (tn->mWeponSph.mSph.mCenter.z==46 && !(tn->mCoCyl.mObjCo.mSPrm&1))) &&
            (tn->speed.y==0)==(i==0) && (dr.mShakeAmplitude==8000)==(i==0),"case=%d",i);
    }
}
static void combat(){
    setup(5);
    gabi::Local<DamageInfo> info;
    tn->mDefenceSph.mObjTg.mRPrm=1;
    hybridCheck("darknut-guard",read(tn,info).defenceHit && guards==1 &&
        tn->mDamageReaction.mPushback==-10,"guard");
    phase(true);tn->mDefenceSph.mObjTg.mRPrm=0;tn->mTgCyl.mObjTg.mRPrm=1;
    hybridCheck("darknut-guard",read(tn,info).hitPart==2 && tn->mNoDamageTimer==5 &&
        !read(tn,info).hitPart,"body after guard");
    tn->mDamageReaction.mHitStunTimer=10;tn->mTargetAngle=230;
    hybridCheck("darknut-stun",held(tn,true) && finishes==1 && tn->speedF==-30 &&
        tn->mDamageReaction.mTurnTargetY==230,"held AI swallowed stun");
    tn->mDamageReaction.mKnockedDown=1;
    hybridCheck("darknut-stun",!held(tn,true),"down");
    setup(4);
    for(int i=0;i<6;++i){
        if(i)phase(i%2);
        tn->mDefenceSphPos.z=4*i;
        tn_guardSample(tn);
        hybridCheck("darknut-joint",tn->mDefenceSphPos.z==(i?4*i-4:0),"phase=%d",i);
    }
    ++tn->mBsPcId;phase(false);tn->mDefenceSphPos.z=60;tn_guardSample(tn);
    hybridCheck("darknut-joint",tn->mDefenceSphPos.z==60,"reuse");
    for(int m:{0,1,2}){
        setup(1);mode=m;wwhd_t60_dt=m==1?1.f:.5f;
        publish(tn);
        hybridCheck("darknut-native",nativeSets==1 && massSets==1,"mode=%d",m);
        tn_t60_co_restore(tn);wwhd_t60_dt=.5f;
    }
}
int main(){
    SetErrorMode(3);
    if(VirtualAlloc(PPC_MEM_BASE,0x60000,0x3000,4)!=PPC_MEM_BASE)return 2;
    Cpu cpu{};gabi::cpu=&cpu;cpu.r[1]=0x50000;
    ranks[5][7]=75;ranks[7][5]=25;
    for(int i=0;i<=5;++i)for(int j=0;j<=11;++j)bodies(i,j);
    airborne();combat();
    return hybridResults();
}
