// Source paths selected by hybrid_forest_motion.ps1. No game resources.
#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <utility>
using s8=signed char; using s16=short; using u32=unsigned; using u8=unsigned char; using f32=float; using BOOL=int;
constexpr int TRUE=1;
unsigned now, pass=1, divisions=2, token, tokenKey;
bool closing;
float delta=.5f;
int decisions, physical, swapped, registrations, reactions, flames, solves, cuts;
namespace t60 {
bool tick30(){return closing;}
float dt(){return delta;}
int steps(){return int(divisions);}
}
unsigned t60_step_counter(){return now;}
float t60_set_dt(float dt){return std::exchange(delta,dt);}
void t60py_swap_begin(){++swapped;}
void t60py_swap_end(){--swapped;}
void wwhd_t60_latch_set(unsigned a,unsigned b){tokenKey=a;token=b;}
bool wwhd_t60_latch_pending(unsigned k,unsigned s){return k==tokenKey && s==token;}
extern "C" {
__attribute__((visibility("default"))) unsigned wwhd_fork_hybrid(){return pass;}
__attribute__((visibility("default"))) unsigned wwhd_fork_hit_stop_steps=0;
}
namespace t60w {template<class T> void morfPictureCalc(T* a){a->calc();}}
namespace gabi {
unsigned char poseBytes[129*0x30+2]{};
template<class T> T* at(unsigned p){return reinterpret_cast<T*>(poseBytes+p);}
template<class T> struct Local {
    T p{};
    T* get(){return &p;}
    T* operator->(){return &p;}
    T& operator*(){return p;}
    operator T*(){return &p;}
};
unsigned ea(const void* p){return unsigned(uintptr_t(p));}
float fadds_ppc(float a,float b){return a+b;}
float fsubs_ppc(float a,float b){return a-b;}
float fmadds(float x,float y,float z){return std::fma(x,y,z);}
int ftoi(float v){return int(v);}
auto guest_fn(const void* p){return p;}
}
#include "d/actor/d_a_bmd_btd_hybrid.h"
#include "d/actor/d_a_bmd_hybrid.h"
namespace fork60::surface_rate {void publish(unsigned,bool value){assert(value);}}
struct cXyz {
    float x=0,y=0,z=0;
    void set(float a,float b,float c){x=a;y=b;z=c;}
    void copy(cXyz a){*this=a;}
};
struct Mtx34 {s16 heading{}; cXyz pos;} matrix,mouthMatrix;
struct Ang {s16 x{},y{},z{};};
struct Base {
    u32 mBsPcId=1; int health=4,mNoResetFlg1=0;
    struct {cXyz pos;Ang angle;} current,home;
    cXyz speed,eyePos;
    Ang shape_angle;
    float speedF{};
    struct {int flags; cXyz position;} attention_info;
};
using fopAc_ac_c=Base;
struct Model {
    Mtx34 mat[18];
    unsigned joints=18;
    Model* getModelData(){return this;}
    unsigned getJointNum(){return joints;}
    void setBaseTRMtx(Mtx34* m){mat[0]=*m;}
};
using J3DModel=Model;
struct Anim {
    unsigned mpTransformInfo=0,mpQuat=0;
    float mFrameCtrl{},mCurMorf{},mPrevMorf{};
    Model model;
    Model* getModel(){return &model;}
    Anim* get(){return this;}
    Anim* operator->(){return this;}
    void play(cXyz*,int,int){mFrameCtrl+=delta;mCurMorf+=delta;}
    void calc(){
        if(mpTransformInfo){
            assert(delta==1);
            std::memset(gabi::poseBytes+1,13,129*0x30);
        }
        for(int i=0;i<18;++i)model.mat[i].pos.x=i+mFrameCtrl;
    }
};
struct Shape {
    bool hit{},at{},co{};
    float r{},h{};
    cXyz p;
    void* GetTgHitObj(){return this;}
    cXyz* GetTgHitPosP(){return &p;}
    bool ChkTgHit(){return hit;}
    void SetC(cXyz* v){p=*v;}
    void SetR(float v){r=v;}
    void SetH(float v){h=v;}
    void OnAtSPrmBit(int){at=true;}
    void OffAtSPrmBit(int){at=false;}
    void OnCoSPrmBit(int){co=true;}
    void OffCoSPrmBit(int){co=false;}
};
void dComIfG_Ccsp_Set(Shape*){++registrations;}
void cLib_addCalc2(float* p,float goal,float gain,float cap){*p+=delta*std::clamp((goal-*p)*gain,-cap,cap);}
float REG0_F(int){return 0;}
float cM_ssin(int a){return float(sin(short(a)*3.141592653589793/32768.));}
float cM_scos(int a){return float(cos(short(a)*3.141592653589793/32768.));}
short cM_atan2s(float x,float z){return short(atan2(x,z)*32768/3.141592653589793);}
Mtx34* calc_mtx(){return &matrix;}
void cMtx_YrotS(Mtx34* a,s16 b){a->heading=b;}
void cMtx_YrotM(Mtx34* a,s16 b){a->heading+=b;}
void cMtx_XrotM(Mtx34*,s16){}
void cMtx_ZrotM(Mtx34*,s16){}
void MtxTrans(float x,float y,float z,bool){matrix.pos={x,y,z};}
void MtxPosition(cXyz* v,cXyz* dst){dst->set(matrix.pos.x+cM_ssin(matrix.heading)*v->z,matrix.pos.y,matrix.pos.z+cM_scos(matrix.heading)*v->z);}
void PSMTXCopy(Mtx34* a,Mtx34* b){*b=*a;}
void PSVECAdd(cXyz* a,cXyz* b,cXyz* dst){dst->set(a->x+b->x,a->y+b->y,a->z+b->z);}
void cXyz_mi(cXyz* a,cXyz* dst,cXyz* b){dst->set(a->x-b->x,a->y-b->y,a->z-b->z);}
float PSVECSquareMag(cXyz* a){return a->x*a->x+a->y*a->y+a->z*a->z;}
float std_sqrtf(float a){return sqrtf(a);}
int dComIfG_Bgsp(){return 0;}
struct bmd_class : Base {
    int mTimers[4]{},mMode=0,mSubMode=1,mVineCount=20,mFrameCounter=0,mTurnSpeed=0,mTurnTargetAngleY=0;
    float mGroundY{},gravity=-3,mBobHeight{};
    cXyz mTargetPos{0,0,1000};
    struct {int calls=0;void CrrPos(int){++calls;}} mAcch;
    Shape mBodySph,mCoCyl,mCoreSph;
    int mDamageTimer{},mCoreMode{},mCoreEffTimers[3]{},mDemoMode{},mBlurRate{},mKankyoMode{};
    Ang mCoreSway[2];
    float mColBlend{};
    int mFlowerState=0,mPushTimer=0;
    float mPushRadius=0;
};
void flowerPhysical(bmd_class*){++physical;}
enum {ACT_WAIT,ACT_ATTACK,ACT_DAMAGE,ACT_END=11};
enum {ATTACK_JAB,ATTACK_PUNCH,ATTACK_FIRE,ATTACK_HIGH_FIRE,ATTACK_SIDE_FIRE,ATTACK_TURNING_PUNCH};
struct btd_class : Base {
    int mRockHitState{},mAction=1,mAttackType{},mGohmaState{},mTimers[2]{},mActionState{},mAtMode{},mHandCylMode{},mAttackHand{};
    s16 mNeckAngleY{},mHeadAngleY{},mNeckAngleX{},mTurnScale{},mTurnMaxStep{},mTurnTargetAngleY{},mLookMode{},mNeckTargetAngleX{};
    float mFireSize{};
    struct Drop {int mState{};cXyz mPos,mSpeed;} mBtdSibukiS[50];
    Shape mSibukiSphs[50];
    int mSplashPopCount{};
} gohma;
struct {struct {struct {unsigned v;} mpPlayer;} mPlayerInfo[1];} play;
struct {short shorts[10];} l_debugRegisters;
Base player;
auto* btdPlay(){return &play;}
auto* btdPlayer(unsigned){return &player;}
unsigned btdGuest_get_anm(unsigned){return 123;}
bool takeRock(btd_class*,bool){return false;} // exercised by hybrid_boss_rock
void rockPose(btd_class*,bool){assert(false);}
bool interrupt=false;
void btdGuest_damage_check(unsigned){++reactions;if(interrupt)gohma.mAction=ACT_DAMAGE;}
void btdActionTrack(btd_class*,unsigned){}
void gohmaBody(btd_class*,bool half){assert(half);++physical;}
void gohmaEye(btd_class*){}
struct HeadFlight {void half(btd_class*){} void close(btd_class*){}} headFlight;
int sweeps,starts,pops,damage,finish;
using BmdVectorWords=cXyz;
using daPy_py_c=Base;
using dCcD_GObjInf=Shape;
struct CcAtInfo {Shape* mpObj; cXyz* pParticlePos;};
void fopAcM_monsSeStart(Base*,int,int){}
void fopAcM_seStartCurrent(Base*,int,int){}
enum {JA_SE_CV_BKM_DAMAGE,JA_SE_LK_LAST_HIT};
Base* cc_at_check(Base* a,CcAtInfo* info){
    assert(info->mpObj->hit && info->pParticlePos==&info->mpObj->p);
    ++damage; --a->health; return &player;
}
struct dComIfG_inf_c {struct {float mItemLifeCount;} play;} game;
auto* dComIfGp_get(){return &game;}
void dScnPly_setPauseTimer(int n){assert(n==8);++finish;}
namespace mDoAudioApi {void bgmStop(int n){assert(n==30);}}
btd_class* btdActor(unsigned a){assert(a==gabi::ea(&gohma));return &gohma;}
template<class T> T* mapped(unsigned a){
    unsigned offset=a-gabi::ea(&gohma);
    assert(offset+sizeof(T)<=sizeof(gohma));
    return reinterpret_cast<T*>(reinterpret_cast<char*>(&gohma)+offset);
}
auto* btdSplash(unsigned a){return mapped<btd_class::Drop>(a);}
auto* btdVector(unsigned a){return mapped<cXyz>(a);}
void btdExecCalc(unsigned a,float v,float gain,float cap){cLib_addCalc2(mapped<float>(a),v,gain,cap);}
void btdExecSound(btd_class*,unsigned,unsigned){++pops;}
void btdExecSimple(unsigned,unsigned){}
void btdGuest_cXyz_op_sub(unsigned a,cXyz* out,unsigned b){
    assert(a==gabi::ea(&player.current.pos));cXyz_mi(&player.current.pos,out,btdVector(b));
}
bool btdGuest_dCcD_GObjInf_ChkAtHit(unsigned obj){return mapped<Shape>(obj)->hit;}
void btdGuest_dCcD_Sph_StartCAt(unsigned obj,unsigned p){++starts;mapped<Shape>(obj)->SetC(btdVector(p));}
void btdGuest_dCcD_Sph_MoveCAt(unsigned obj,unsigned p){++sweeps;mapped<Shape>(obj)->SetC(btdVector(p));}
void btdExecSetCollision(unsigned obj){mapped<Shape>(obj)->hit=false;++registrations;}
void btdExecDebrisMove(btd_class*){}
float extent;
void btdActionFireCollision(btd_class* a,unsigned,bool){++flames;extent=a->mFireSize;}
float btdGuest_sqrtf(float a){return std::sqrt(a);}
int btdGuest_cM_atan2sFullResult(float a,float b){return cM_atan2s(a,b);}
struct BmdfootBoss {float mGroundY=0;};
using BmdhandBossView=BmdfootBoss;
BmdfootBoss parent,*boss=&parent;
void s_a_d_sub(){}
void* fpcM_Search(const void*,void*){return &parent;}
int fopAcM_searchPlayerAngleY(Base*){return 0;}
Base* dComIfGp_getPlayer(int){return &player;}
struct {int mAttackAngle=3500,mSplashFollow=0;float mSplashGravity=1;} l_HIO;
enum {Bmdfoot_Wait,Bmdfoot_Attack1,Bmdfoot_Attack2,Bmdfoot_Damage};
float REG_F(int,int){return 0;}
int fopAcM_GetParam(Base*){return 0;}
struct bmdfoot_class : Base {
    int mAction=1,mMode=4,mFrameCounter{},mUgMode=0;
    cXyz mUgPos,mTipPos;
    Ang mUgAngle;
    float mUgDistance{},mAimSpeed{};
    s16 mAimAngle{},mSwayPhase{},mTimers[4]{};
    cXyz mJointRot[18]; float mJointSwayAmp[17]{};
    Anim mpBodyVineMorf,mpFloorVineMorf;
    Shape mSph[5];
};
struct Foot : fork60::forest::Pair {
    fork60::forest::Point half[18],before[18],ug;
    bool history,chasing,near; fork60::forest::Point player,middle;
    short heading;
    float distance;
} foot;
Foot& footStroke(bmdfoot_class*){return foot;}
void footRoot(bmdfoot_class*){}
void footOrigins(Model* m, fork60::forest::Point* p){for(int i=0;i<18;++i)p[i].read(m->mat[i].pos);}
struct {int values[5];} col_joint1{{0,2,4,6,8}},col_joint2{{1,2,3,4}};
void sph_set(Shape* a,cXyz* b,float r){a->SetC(b);a->SetR(r);}
Mtx34* Bmdfoot_getAnmMtx(Model* m,int j){return &m->mat[j];}
enum {Bmdhand_Attached,Bmdhand_Cut,Bmdhand_BossDown,Bmdhand_Disappear,Bmdhand_Intro};
struct bmdhand_class : Base {
    Shape mEyeSph,mChainSph;
    Anim mpMorf;
    int mAction{},mHandStep=1,mCcOffTimer{},mTimers[4]{},mIntroStep{},mFrameCounter{};
    float mDriftZ{},mDriftY{},mSegmentLength{},mSwayAmp{},mHandScale{},mHandMoveRate{};
    cXyz mHandPos,mHandTargetPos,mCeilingPos,mHandModelPos;
    struct {cXyz mPos;} mChain[20];
};
struct Hand {bool cut,dropped,lifted;void start(bmdhand_class*){}} hand;
Hand& handInterval(bmdhand_class*){return hand;}
void handRoot(bmdhand_class*){}
void handCeiling(bmdhand_class*){}
void control1(bmdhand_class*){++solves;}
void control2(bmdhand_class*){}
void control3(bmdhand_class*){}
void cut_control(bmdhand_class*){++cuts;}
void cut_control3(bmdhand_class*){}
void start_control1(bmdhand_class*){}
void start_control2(bmdhand_class*){}
#include "motion.inc"

int main(){
    Anim big;
    big.model.joints=129;
    big.mpTransformInfo=1; big.mpQuat=1+129*0x20;
    fork60::forest::pose(&big,(cXyz*)nullptr);
    for(unsigned char b:gabi::poseBytes)assert(!b);
    assert(big.model.mat[1].pos.x==1.5f && delta==.5f && !big.mFrameCtrl);
    using namespace fork60::forest;
    for(bool first:{true,false}){
        Flight flight;
        cXyz p{0,128,0},v{4,19,-2};
        double y=128,vy=19;
        for(int i=0;i<30;i++){
            // Independent sum of discrete native moves. All numbers
            // are exactly representable binary fractions in this range.
            double next=vy-3;
            double dy=first ? next : vy;
            flight.advance(p,v,-3,first);
            assert(p.x==4*i+2 && p.z==-2*i-1);
            assert(p.y==y+dy/2+.375 && v.y==vy-1.5);
            flight.finish(p,v,-3,first);
            y+=dy;vy=next;
            assert(p.y==y && v.y==vy);
        }
        flight.advance(p,v,-3,first);
        p.x+=1;v.y+=4;
        flight.finish(p,v,-3,first);
        assert(p.x==125 && p.y==y+vy-(first?3:0)+2);
    }
    bmd_class a;
    bmdfoot_class f;
    bmdhand_class h;
    for(unsigned view:{0u,2u,1u}){
        pass=view; physical=decisions=registrations=0;
        daBtd_Execute(&gohma);daBmd_Execute(&a);daBmdhand_Execute(&h);daBmdfoot_Execute(&f);
        assert(decisions==(view==0?4:0));
        assert(physical==(view==1?2:0));
        assert(registrations==(view==1?7:0));
    }
    assert(f.mpBodyVineMorf.mFrameCtrl==0 && f.mpBodyVineMorf.model.mat[16].pos.x==16.5f);
    now+=2;f.mFrameCounter=1;registrations=0;
    daBmdfoot_Execute(&f);
    for(int i=0;i<5;i++)assert(f.mSph[i].at && !f.mSph[i].co && f.mSph[i].p.x==2*i+2.5f);
    f.mAction=2;f.mMode=5;registrations=0;
    daBmdfoot_Execute(&f);
    assert(registrations==5 && f.mSph[4].co && !f.mSph[4].at && f.mSph[0].p.x==1.5f);
    f.mMode=3;f.mUgMode=2;player.current.pos.z=1000;f.mFrameCounter=-1;registrations=0;
    daBmdfoot_Execute(&f);
    assert(f.mUgPos.z==10 && f.mUgDistance==10 && registrations==1);
    for(int n=0;n<20;n++) h.mChain[n].mPos.x=float(n);
    for(int n=0;n<4;n++){
        h.mFrameCounter=n;registrations=0;
        daBmdhand_Execute(&h);
        assert(registrations==2 && h.mEyeSph.p.x==6 && h.mChainSph.p.x==3+4*((n+1)%4));
    }
    h.mChainSph.hit=true;registrations=0;
    daBmdhand_Execute(&h);
    assert(hand.cut && cuts==1 && registrations==0);
    h.mCcOffTimer=1;daBmdhand_Execute(&h);assert(!hand.cut && registrations==0);
    for(int type=0;type<=5;type++){
        gohma.mAttackType=type;gohma.mGohmaState=2;
        daBtd_Execute(&gohma);
        assert(gohma.mAtMode==(type==0?1:type==1||type==5?2:0));
        gohma.mGohmaState=3;gohma.mAttackHand=1;gohma.mFireSize=.5f;
        daBtd_Execute(&gohma);
        assert(gohma.mHandCylMode==(type==1?3:type==2?1:0));
    }
    assert(flames==2 && extent==.45f);
    gohma.mAttackType=2;gohma.mGohmaState=4;gohma.mTimers[0]=1;
    daBtd_Execute(&gohma);assert(flames==2);
    gohma.mTimers[0]=0;daBtd_Execute(&gohma);assert(flames==3);
    interrupt=true;daBtd_Execute(&gohma);assert(flames==3 && !gohma.mHandCylMode);
    FlowerMotion motion{};
    a.speedF=3;motion.advance(&a);
    assert(a.current.pos.z==1.5f && a.mAcch.calls==1);
    a.current.pos.x+=1;now++;motion.resume(&a);
    assert(a.current.pos.x==1 && a.current.pos.z==0);
    // v[n]=v0+n*d, sum over 1..n extends to n=1/2.
    for (int dir : {-1,1}) {
        a.speedF=dir<0 ? 4.f : 2.f;
        float v0=a.speedF;
        motion.advance(&a);
        assert(a.current.pos.z==.5f*v0+dir*.0375f && a.speed.z==v0+dir*.05f);
        ++now;motion.resume(&a);assert(a.current.pos.z==0 && a.speedF==v0);
    }
    a.mMode=3;a.mSubMode=1;a.current.pos.y=50;a.speed.y=-22;
    a.gravity=0;a.mTimers[0]=31;
    motion.advance(&a);assert(a.current.pos.y==39.375f && a.speed.y==-23.5f);
    ++now;motion.resume(&a);a.gravity=-3;a.mTimers[0]=30;
    motion.advance(&a);assert(a.current.pos.y==39.375f && a.speed.y==-23.5f);
    ++now;motion.resume(&a);assert(a.current.pos.y==50 && a.speed.y==-22);
    a.current.pos.y=8;motion.advance(&a);assert(a.current.pos.y==0 && a.speed.y==10);
    ++now;motion.resume(&a);assert(tokenKey==gabi::ea(&a.mGroundY) && token==(now^a.mBsPcId));
    closing=true;
    assert(landing(&a) && a.current.pos.y==5.375f && a.speed.y==8.5f);
    closing=false;
    a.mPushTimer=2;flowerShapes(&a,true);assert(a.mCoCyl.r==25 && a.mPushTimer==2);
    closing=true;
    {Decision close;flowerShapes(&a,false);assert(a.mCoCyl.r==50 && a.mPushTimer==1);}
    Protection guard{};int timer=8;guard.start(1,timer);
    for(int i=0;i<8;i++){
        assert(guard.count(1,timer,false) && timer==8-i);
        assert(guard.count(1,timer,true) && timer==7-i);
    }
    assert(!timer);
    timer=4;guard.start(1,timer);assert(!guard.count(2,timer,true)&&timer==4);
    closing=true;
    {Decision close;assert(delta==1 && swapped==1);}
    assert(delta==.5f && !swapped);
    for(bool first:{false,true}){
        bmd_class core;core.mFlowerState=1;
        core.mCoreSph.hit=true;closing=!first;damage=finish=0;
        core_damage_check(&core,&player);
        assert(core.health==3 && damage==1 && core.mCoreMode==1 && core.mDamageTimer==8);
        closing=first;core_damage_check(&core,&player);assert(damage==1 && !finish);
        core.mDamageTimer=0;core.health=1;closing=!first;
        core_damage_check(&core,&player);
        assert(core.health==0 && finish==int(!first));
        closing=true;core_damage_check(&core,&player);
        assert(finish==1 && core.mMode==11 && core.mDamageTimer==20000);
        core_damage_check(&core,&player);assert(finish==1);
    }
    bmd_class water;water.mFlowerState=1;
    player.mNoResetFlg1=0x20000;player.current.pos.z=300;finish=0;
    closing=false;core_damage_check(&water,&player);assert(!finishCore);
    player.current.pos.z=299;core_damage_check(&water,&player);assert(finishCore);
    player.current.pos.z=301;player.mNoResetFlg1=0;closing=true;core_damage_check(&water,&player);
    assert(finish==1 && water.mMode==11);
    for(bool first:{false,true}){
        auto& drop=gohma.mBtdSibukiS[0];
        auto& sph=gohma.mSibukiSphs[0];
        drop={1,{0,100,0},{4,1,0}};
        pops=starts=sweeps=registrations=0;
        for(int tick=1;tick<=4;tick++){
            closing=tick%2==0;++now;
            btdExecSplashMove(&gohma);
            const double t=tick*.5;
            assert(drop.mPos.y==100+t-t*(t+1)/2 && drop.mSpeed.y==1-t);
            assert(registrations==std::max(0,tick-2));
            if(tick==(first?3:4)){sph.hit=true;break;}
        }
        assert(starts==1 && sweeps==int(!first));
        const float last=sph.p.y;
        closing=!closing;++now;btdExecSplashMove(&gohma);
        assert(pops==1 && !drop.mState && drop.mPos.y==last);
        ++now;btdExecSplashMove(&gohma);assert(pops==1);
    }
    puts("HYBRID_CHECK forest motion, boss execute guards and part submissions passed");
}
