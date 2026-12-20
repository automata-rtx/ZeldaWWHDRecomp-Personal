// No game resources. Real actor branches are extracted by hybrid_tower_actors.ps1.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
#include <utility>
#include <vector>
#include "hybrid_checks.h"
using u32=unsigned; using s32=int; using s16=short; using s8=signed char;
using u8=unsigned char; using u16=unsigned short; using f32=float; using BOOL=int;
constexpr int TRUE=1;
unsigned pass=1, count=2, stamp=10;
bool closing=false;
float dt=.5f;
extern "C" __attribute__((visibility("default"))) unsigned wwhd_fork_hybrid(){return pass;}
namespace t60 {
bool tick30(){return closing;}
unsigned steps(){return count;}
float dt(){return ::dt;}
}
unsigned t60_step_counter(){return stamp;}
float t60_set_dt(float t){return std::exchange(dt,t);}
std::unordered_map<unsigned,unsigned> tags;
void wwhd_t60_latch_set(unsigned k,unsigned t){tags[k]=t;}
bool wwhd_t60_latch_pending(unsigned k,unsigned t){
    if(tags.count(k) && tags[k]==t)return true;
    tags.erase(k);return false;
}
void step(bool close){++stamp;closing=close;dt=.5f;}
namespace gabi {
template<class T> struct Local {
    T data{};
    T* get(){return &data;}
    T* operator->(){return get();}
    operator T*(){return get();}
};
std::unordered_map<unsigned,void*> ptrs;
unsigned ea(void* p){unsigned k=unsigned(uintptr_t(p));ptrs[k]=p;return k;}
float fmadds(float a,float b,float c){return std::fma(a,b,c);}
int ftoi(float v){return int(v);}
}
#include "d/actor/d_a_tower_hybrid.h"
struct cXyz {
    float x{},y{},z{};
    void set(float a,float b,float c){x=a;y=b;z=c;}
    void copy(const cXyz& v){*this=v;}
};
struct csXyz {short x{},y{},z{};};
struct fopAc_ac_c {
    u32 mBsPcId=9,actor_status=0;
    struct {cXyz pos;csXyz angle; int roomNo{};} current;
    csXyz shape_angle;
    cXyz speed,eyePos,scale{1,1,1};
    struct {cXyz position; u32 flags{};} attention_info;
    float speedF=0,gravity=-4;
    int health=8,mCutType{},mHammerHitTimer{},mHammerHitMode{};
    struct {int mColorK0;} tevStr;
} linkActor;
auto dComIfGp_getPlayer(int){return &linkActor;}
struct dCcD_Stts {struct {auto get(){return &linkActor;}} mp_actor;};
struct dCcD_GObjInf {unsigned mAtType=0;dCcD_Stts* mStts{};};
struct Sphere {
    struct {cXyz pos; float radius{};} mSph;
    void OnAtSPrmBit(int v){mObjAt.mSPrm|=v;}
    void OffAtSPrmBit(int v){mObjAt.mSPrm&=~v;}
    void OnTgSPrmBit(int v){mObjTg.mSPrm|=v;}
    void OffTgSPrmBit(int v){mObjTg.mSPrm&=~v;}
    void SetAtSpl(int){}
    struct {cXyz mHitPos;} mGObjTg;
    cXyz center;
    float radius{};
    bool hit{},co{};
    dCcD_GObjInf source;
    bool ChkTgHit(){return hit;}
    void ClrTgHit(){hit=false;}
    void* GetTgHitObj(){return &source;}
    bool ChkCoHit(){return co;}
    cXyz* GetTgHitPosP(){return &center;}
    void SetC(cXyz* v){center=*v;}
    void SetR(float r){radius=r;}
    struct {unsigned mRPrm{},mSPrm{};} mObjAt,mObjTg,mObjCo;
};
struct Anim {
    float t=10,elapsed{};
    float getFrame(){return t;}
    void play(cXyz*,int,int){elapsed+=dt;}
} anim;
enum { ACTION_FLY,ACTION_UP_FLY,ACTION_LANDING,ACTION_WAIT,ACTION_JUMP,
       ACTION_KUTI_ATTACK,ACTION_JIDA_ATTACK,ACTION_FLY_ATTACK,ACTION_WIND_ATTACK,
       ACTION_KAMEN_DEMO,ACTION_END,ACTION_START=15,ACTION_T_FLY=100,ACTION_T_LASTATTACK=102,ACTION_T_DOWN };
struct bdk_eff_s {
    int mType{},mLifeTimer=100,mFrameCounter{},mBlowTimer{};
    float mSpeedF{},mSpeedY{};
    cXyz mPos;csXyz mSpin,mAngle;Sphere mSph;
};
struct bdk_class:fopAc_ac_c {
    cXyz mHeadPosOld,mHeadAtPos,mBodyCenter,mFootPos[2],mTakeoffSmokePos;
    Sphere mHeadAtSph,mBodyCCSph,mFootCCSph[2];
    int mFootAtStarted{};
    struct {void SetWall(float,float){}} mAcchCir;
    struct {void CrrPos(int){} bool ChkGroundHit(){return false;}} mAcch;
    struct Status {
        struct {bdk_class* owner{}; auto get(){return owner;}} mp_actor;
        void Init(int,int,bdk_class* a){mp_actor.owner=a;}
    } mMaskPieceStts,mEffStts;
    Sphere mMaskPieceSph[4];
    cXyz mMaskPieceSpeed[4],mMaskPiecePos[4];
    float mMaskPieceSlideSpeed[4]{},mMaskPieceSpinRate[4]{};
    short mMaskPieceSlideYaw[4]{};
    struct {short mTargetRoll[4]{},mTargetYaw[4]{};} angles;
    Anim* mpMorf=&anim;
    int mAction=ACTION_FLY_ATTACK,mState=1,mAttackPart{},mReturnToBase{},mTimers[5]{},mFrameCounter{};
    cXyz mTargetPos,mHeadPos;
    float mTargetSpeed{},mTurnSpeed{},mSpeedStep{},mTurnSpeedRate=1,mTargetOffset{};
    Sphere mHeadTgSph,mTosakaTgSph;
    s16 mTosakaSwingOn{},mTosakaYaw{},mTosakaRoll{},mTosakaPhase{};
    s16 mTosakaWobbleYawA{},mTosakaWobbleYawB{},mTosakaWobbleRollA{},mTosakaWobbleRollB{};
    int mDamageTimer{},mTosakaHitTimer{},mMaskBreakStage{},mTowerBattle{},mHitCount{},mGroundTimer{};
    int mFlyAnm{},mTargetAngleY{},mLookAtPlayer{};
    int mHitAngleY{},mMaskShakeTimer{},mFinalHitHigh{},mDemoMode{};
    bdk_eff_s mEff[40];
    struct {int calls{};void Move(){++calls;}} mStts;
};
#define REG0_F(i) 0.f
#define REG8_F(i) 0.f
#define REG_F(i,j) 0.f
#define REG0_S(i) 0
#define REG_S(i,j) 0
using std::sqrt;
float fadds_ppc(float x,float y){return x+y;}
float fsubs_ppc(float x,float y){return x-y;}
float std_sqrtf(float x){return sqrt(x);}
void bdk_fcopy(float& a,float b){a=b;}
void cXyz_mi(cXyz* a,cXyz* out,cXyz* b){out->set(a->x-b->x,a->y-b->y,a->z-b->z);}
void PSVECAdd(cXyz* a,cXyz* b,cXyz* out){out->set(a->x+b->x,a->y+b->y,a->z+b->z);}
constexpr double unit=3.141592653589793/32768;
short cM_atan2s(float x,float z){return short(std::atan2(x,z)/unit);}
float cM_ssin(int f){return std::sin(f*unit);}
struct Rotation {int x{},y{};} rot;
auto calc_mtx(){return &rot;}
void cMtx_YrotS(Rotation* r,int y){*r={0,y};}
void cMtx_XrotM(Rotation* r,int x){r->x=x;}
void MtxPosition(cXyz* a,cXyz* b){
    double d=a->z*std::cos(rot.x*unit);
    b->set(d*std::sin(rot.y*unit),a->y*std::cos(rot.x*unit)-a->z*std::sin(rot.x*unit),d*std::cos(rot.y*unit));
}
void cLib_addCalc2(float* p,float to,float rate,float limit){*p+=std::clamp((to-*p)*rate,-limit,limit);}
void cLib_addCalcAngleS2(short* p,short goal,int rate,int limit){*p+=std::clamp(short(goal-*p)/rate,-limit,limit);}
struct {float mFlySpeed=10,mWalkSpeed=8,mFlyAttackSpeed=20;} tuning;
auto& BdkMove_hio(){return tuning;}
int fopAcM_searchPlayerAngleY(...){return 0;}
float bdk_dist(...){std::abort();}
void cLib_addCalcPos2(...){std::abort();}
void t_fly(...){std::abort();}
struct {cXyz center_pos;} act;
auto& BdkAct_statics(){return act;}
void t_down(bdk_class* i_this){
#include "down.inc"
}
void t_lastattack(...){std::abort();}
void jida_attack(...){std::abort();}
#include "flight.inc"
void checkFlight(){
    bdk_class b;
    linkActor.current.pos={1000,0,0};
    step(false);
    firstMovement(&b);
    assert(dt==.5f && b.mAttackPart==2 && b.mState==1 && b.current.angle.y==200);
    // Independent trigonometric displacement for a 400-unit limited turn.
    assert(std::abs(b.current.pos.x-.5*std::sin(400*unit))<1e-7);
    assert(std::abs(b.current.pos.z-.5*std::cos(400*unit))<1e-7);
    step(true);
    assert(bdkStroke.resume(&b,b.mAction,b.mState,b.mTurnSpeedRate));
    pos_move(&b);bdkStroke.finish(&b);
    assert(std::abs(b.current.pos.z-std::cos(400*unit))<1e-7 && b.current.angle.y==400);
    b={}; b.mAction=ACTION_LANDING;b.mState=3;b.speed={19,-12,-8};
    b.current.pos.y=100;
    step(false);firstMovement(&b);
    assert(b.current.pos.y==94.5f && b.speed.y==-14);
    assert(std::abs(b.current.pos.x-19/(1+sqrt(.9)))<1e-6);
    b.current.pos.y=96;b.speed.y=8; // terrain impulse must survive close
    step(true);assert(bdkStroke.resume(&b,b.mAction,b.mState,b.mTurnSpeedRate));
    assert(b.current.pos.y==96 && b.speed.y==8);
    b.current.pos.y+=b.speed.y;b.speed.y+=b.gravity;
    bdkStroke.finish(&b);
    assert(b.current.pos.y==100 && b.speed.y==6);
    b={};b.mAction=ACTION_WAIT;b.mState=2;b.speed.y=10;
    step(false);firstMovement(&b);
    assert(b.current.pos.y==5.5f && b.current.pos.z==.5f && b.current.angle.y==250);
    step(true);++b.mBsPcId;
    assert(!bdkStroke.resume(&b,b.mAction,b.mState,b.mTurnSpeedRate));
    b={};b.mState=12;b.speed.y=-2;step(false);firstMovement(&b);
    assert(b.current.pos.y==-.25f && b.speed.y==-1);
    b={};b.mAction=ACTION_T_DOWN;b.mState=1;b.mTimers[0]=1;
    b.speed.y=-20;b.current.pos.y=9000;
    step(false);firstMovement(&b);
    assert(b.current.pos.y==8990.625f && b.speed.y==-22.5f && b.mTimers[0]==1);
    for(float f:{35.5f,36.f}){
        b={};b.mAction=ACTION_KUTI_ATTACK;b.mState=2;anim.t=f;
        step(false);firstMovement(&b);assert(b.mAttackPart==(f<36));
    }
}

int registrations{},terrain{},landings{};
u32 play_bomb(){return 0;}
int blastHits{}, blastMass{}, flightMasses{}, removed{};
void bomb_cCcS_Set(u32,Sphere* s){
    ++registrations;
    if (s->mObjAt.mSPrm&1) {
        assert(s->radius==200 && !(s->mObjCo.mSPrm&1) && !(s->mObjTg.mSPrm&1));
        ++blastHits;
    }
}
void bomb_dCcMassS_Mng_Set(u32,Sphere* s,int){
    if(s->mObjAt.mSPrm&1) ++blastMass; else ++flightMasses;
}
void bomb_daObj_make_land_effect(...){++landings;}
void bomb_cLib_addCalc(...){std::abort();}
struct daBomb_c:fopAc_ac_c {
    enum {ATTR_STATE_10=0x10,ATTR_STATE_20=0x20,ATTR_STATE_200=0x200,STATE_4=4,STATE_5=5,STATE_7=7};
    int mExplodeCcTimer{},mExplodeFrame{},mExplodeCcSet{},mWaterExplodeEffDone{},mFireEffectSet{},mFuseLit{};
    unsigned mMassCounter{};
    cXyz mFusePos,mFusePos2,mFusePos3,injectedWind;
    bool submerged=false;
    int state() const { return mType!=2?1:mFunc.f==3?0:4; }
    void dispatch(){if(mFunc.f==1)procWait();else if(mFunc.f==3)nextBlast();else std::abort();}
    void nextBlast();
    BOOL execute();
    bool procExplode_init();
    bool checkExplodeCc_cannon();
    bool checkExplodeBg_cannon();
    bool checkExplodeTimer();
    void makeWaterEffect();
    void set_real_shadow_flag(){}
    void anm_play_nut(){std::abort();}
    void makeFireEffect(...){}
    bool chk_water_in(){return submerged;}
    bool chk_lava_hit(){return false;}
    bool chk_dead_zone(){return false;}
    struct {int i=-1;unsigned f=2;} mFunc;
    int mType{},mThrown{},mNoGravityTime{},mDeleteReq{},mNoHit{},mRestTime=20;
    Sphere mSph;
    cXyz mWindVec;
    struct {unsigned m_flags{};int m_gnd{};} mAcch;
    struct {s16 m_wall_angle_y{};} mCir;
    int walls{},matrices{},wind{};
    bool chk_state(int s){return s==state();}
    void set_wind_vec();
    void set_mtx(){++matrices;}
    void procWait_init(){mFunc.f=1;}
    void posMoveF(){
        if(mNoGravityTime)--mNoGravityTime;
        else speed.y+=gravity;
        speed.z=current.angle.y ? -speedF : speedF;
        PSVECAdd(&current.pos,&speed,&current.pos);
    }
    void bgCrrPos(){
        ++terrain;mAcch.m_flags=0;
        if(walls && current.pos.z>=5){current.pos.z=5;mAcch.m_flags=0x10;}
        if(current.pos.y<0){mAcch.m_flags=0x80;current.pos.y=0;}
    }
    int flySounds=0;
    bool cheap=false;
    bool checkExplodeCc(){return mType==2 && mRestTime>0 && checkExplodeCc_cannon();}
    bool checkExplode();
    bool checkExplodeBg(){return mType==2 && checkExplodeBg_cannon();}
    bool waitState_cannon(){++flySounds;return false;}
    void waitState_bomtyu(){std::abort();}
    void bound(float);
    u32 procWait();
    int sample();
};
bool chk_attrState(const daBomb_c*,u32);
int bomb_daBomb_c_procCarry_init(...){return 7;}
bool bomb_daBomb_c_prm_get_cheapEff(daBomb_c* b){return b->cheap;}
namespace bomb_t60 {
constexpr unsigned kProcWait=1,kProcCarry=2,kProcExplode=3;
bool head(daBomb_c*){std::abort();}
void tail(daBomb_c*,bool){std::abort();}
bool carried(daBomb_c* b){return b->actor_status&0x102000;}
#include "throw.inc"
}
int daBomb_c::sample(){
#include "incoming.inc"
    return 0;
}
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-variable"
#include "wait.inc"
#include "hybrid_cannon_flight.h"
#pragma clang diagnostic pop
#include "bound.inc"
void checkBomb(){
    using namespace fork60::tower;
    daBomb_c b;
    step(false);assert(!b.sample());
    headActive();pass=0;assert(!b.sample());pass=2;assert(!b.sample());pass=1;
    b.actor_status=0x2000;assert(!b.sample());b.actor_status=0;
    b.mNoHit=1;assert(!b.sample());b.mNoHit=0;
    b.mType=1;assert(!b.sample());b.mType=0;
    b.mRestTime=1;assert(b.sample() && !terrain && !registrations);
    b.mRestTime=20;b.mSph.hit=true;b.mSph.source.mAtType=0x20;
    assert(b.sample() && !terrain && b.mSph.hit);
    b.mSph.hit=false;b.current.pos.y=200;b.speed.y=15;b.speedF=100;
    for(int i=0;i<8;++i) {
        step(false); // head runs later in the queue
        assert(b.sample() && dt==.5f && b.mRestTime==20-i);
        headActive();
        // Sum v[k] = 15 - 4*k with gravity applied before translation.
        double t=i+.5;
        assert(b.current.pos.y==200+15*t-2*t*(t+1) && b.speed.y==15-4*t);
        assert(b.mSph.center.y==b.current.pos.y+30 && b.mSph.radius==30);
        assert(b.mThrown && b.matrices==i+1 && registrations==i+1);
        assert(b.mSph.center.z==100*t);
        step(true);headActive();assert(!b.sample());assert(b.procWait());
        t=i+1;
        assert(b.current.pos.y==200+15*t-2*t*(t+1) && b.speed.y==15-4*t);
        assert(b.current.pos.z==100*t && b.mRestTime==20-t && terrain==2*t);
    }
    // Midpoint wall reflection spends only half of the reflected velocity.
    b={};b.walls=1;b.current.pos.y=40;b.speedF=20;b.mNoGravityTime=2;
    step(false);assert(b.sample());assert(b.speedF==16 && b.current.angle.y==-32768);
    step(true);b.procWait();assert(b.current.pos.z==-3 && b.mNoGravityTime==1);
    step(false);assert(!b.sample()); // no stale cross-unit fight marker
    headActive();b={};b.current.pos.y=8;b.speed.y=-40;
    assert(b.sample() && landings==1 && b.speed.y==13 && b.current.pos.y==0);
    step(true);b.procWait();assert(b.current.pos.y==5 && b.speed.y==11 && landings==1);
}
void checkPlayerCannon(){
    for(bool late : {false,true}) {
        daBomb_c b;
        b.procWait_init(); b.mType=2; b.current.pos.y=1000;
        b.mWindVec.x=16; float wind=16;
        b.speedF=110; b.speed.y=12; b.gravity=-2.5f; b.mNoGravityTime=8;
        step(late);
        b.cheap=true; bomb_t60::launch(&b); assert(!bomb_t60::flight(&b));
        b.cheap=false; pass=0; bomb_t60::launch(&b); assert(!bomb_t60::flight(&b));
        pass=1; bomb_t60::launch(&b);
        assert(b.sample() && b.current.pos.z==0 && !b.flySounds);
        for(int i=1;i<=32;++i){
            step(late != bool(i&1));
            if(!closing) ++l_counter.mValue;
            assert(b.execute() && dt==.5f);
            if(i&1) wind*=.95f;
            hybridCheck("cannon-wind",b.mWindVec.x==wind,
                "launch=%d step=%d actual=%f expected=%f",late,i,b.mWindVec.x,wind);
            assert(b.mSph.center.z==b.current.pos.z && b.mSph.center.y==b.current.pos.y+30);
            double t=i*.5, g=std::max(0.,t-8);
            hybridCheck("cannon-flight",b.current.pos.z==110*t &&
                b.current.pos.y==1000+12*t-1.25*g*(g+1) && b.speed.y==12-2.5*g &&
                b.mNoGravityTime==std::max(0,8-i/2) && b.mRestTime==20 && b.flySounds==i/2,
                "launch=%d step=%d pos=%f,%f vy=%f delay=%d",late,i,
                b.current.pos.z,b.current.pos.y,b.speed.y,b.mNoGravityTime);
            assert(b.sample()); // a duplicate visit cannot spend a step
        }
        step(!late); b.mSph.co=true;
        assert(b.execute() && b.mFunc.f==3 && b.current.pos.z==1760);
        bomb_t60::forgetShot(&b); assert(!bomb_t60::flight(&b));
    }
    checkCannonImpacts();
    // An incoming gust replaces stale wind on either actor step.
    for(int age:{1,2}){
        daBomb_c b;
        b.procWait_init(); b.mType=2; b.current.pos.y=100; b.speedF=110;
        step(true); bomb_t60::launch(&b);
        for(int i=1;i<=3;++i){
            step(!(i&1)); if(!closing) ++l_counter.mValue;
            b.mSph.hit=i==age; b.mSph.source.mAtType=0x200000;
            b.injectedWind.x=20;
            assert(b.execute());
            hybridCheck("cannon-wind",b.mWindVec.x==(i<age ? 0 : i==3 ? 19 : 20),
                        "gust=%d step=%d wind=%f",age,i,b.mWindVec.x);
        }
        bomb_t60::forgetShot(&b);
    }
}
void clocks(){
    fopAc_ac_c a;
    for(int duration:{3,6,7,10,12,20,30}){
        fork60::tower::Cooldown c{};
        step(false);int timer=duration;c.start(&a,duration);
        for(int i=1;i<=2*duration;++i){
            step(i%2==1);assert(c.tick(&a,timer,!closing));
            assert(timer==duration-i/2);
        }
        step(false);timer=7;c.start(&a,timer);step(true);timer=5;
        assert(!c.tick(&a,timer,false));
    }
    Sphere s;
    s.mObjTg.mRPrm=1;assert(fork60::tower::pending(s));
    s.mObjTg.mRPrm=0;s.mObjAt.mRPrm=1;assert(fork60::tower::pending(s));
    s.mObjAt.mRPrm=0;s.mObjCo.mRPrm=1;assert(fork60::tower::pending(s));
}
using BdkExePlayer=fopAc_ac_c;
struct BdkExePlay {float mBossDeathValue{};} play;
auto dComIfGp_get(){return &play;}
enum {fopAcStts_UNK4000_e=0x4000, JA_SE_CV_DK_LAST_DAMAGE, JA_SE_CM_DK_BREAK_MASK,
      JA_SE_LK_HAMMER_HIT,ID_AK_JN_OK,ID_IT_SN_DK_KAMEN_HAHEN00,JA_SE_CV_DK_DAMAGE,
      dRes_INDEX_BDK_BCK_DAMAGE1_e,dRes_INDEX_BDK_BCK_DAMAGE2_e,dRes_INDEX_BDK_BCK_DAMAGE3_e,
      dRes_INDEX_BDK_BAS_DAMAGE2_e, ID_IT_SN_DK_DMG_HANE_M00,DK_JNT_J_DK_MUNE2_e };
int pauseClock,events,shocks,hits,attack=9,stops,lastSounds,breakSounds;
int& BdkExe_pauseTimer(){return pauseClock;}
void mDoAud_bgmStop_bdk(int n){assert(n==30);++stops;}
void bdk_monsSeStart_e(fopAc_ac_c*,int id,int){assert(id==JA_SE_CV_DK_LAST_DAMAGE);++lastSounds;}
void bdk_seStart(fopAc_ac_c*,int id,int){assert(id==JA_SE_CM_DK_BREAK_MASK);++breakSounds;}
void dComIfGs_onEventBit(int bit){assert(bit==0x3C01);++events;}
struct CcAtInfo_bdk {unsigned pParticlePos,mpActor,mpObj;int mResultingAttackType;};
unsigned at_power_check_bdk(CcAtInfo_bdk* a){a->mResultingAttackType=attack;return gabi::ea(&linkActor);}
void mDoAud_seStart(...){}
int dComIfGp_getReverb(...){return 0;}
int fopAcM_GetRoomNo(...){return 0;}
struct JPABaseEmitter {};
JPABaseEmitter* dComIfGp_particle_set(...){return nullptr;}
void BdkExe_copyVector(cXyz* a,cXyz* b){*a=*b;}
void dKy_SordFlush_set_bdk(...){}
void bdk_StartShock(...){++shocks;}
void def_se_set_bdk(...){}
int cc_at_check_bdk(fopAc_ac_c* a,CcAtInfo_bdk*){--a->health;++hits;return 1;}
void bdk_monsSeStart(...){}
void anm_init(...){}
int bdk_morfAnmMtx(...){return 0;}
void bdk_setGlobalRTMatrix(...){std::abort();}
#include "bdkDamage.inc"
using dCcD_Sph=Sphere;
enum {DK_JNT_J_DK_ATAMA1_e,DK_JNT_J_DK_AGO_e,DK_JNT_J_DK_TOSAKA_A3_e,
      DK_JNT_J_DK_ASHI_L3_e,DK_JNT_J_DK_ASHI_R3_e};
void ccs_Set_bdk(Sphere*){}
void PSMTXCopy(int,Rotation* r){*r={};}
void BdkExe_copyFloat(float& a,float b){a=b;}
float BdkExe_register(int,int){return 0;}
void cM3dGSph_SetR_bdk(auto* s,float r){s->radius=r;}
void cM3dGSph_SetC_bdk(auto* s,cXyz* p){s->pos=*p;}
void dCcD_Sph_StartCAt(Sphere*,cXyz*){}
void dCcD_Sph_MoveCAt(Sphere*,cXyz*){}
#include "bdkCol.inc"
#include "bdkPose.inc"
struct {bool mStopMove{};} l_HIO;
namespace bdk_t60 {int ops(){return 0;}}
namespace t60w {
template<class A> struct Guard {
    bool skip=false,model=false;
    Guard(A*,int){dt=1;}
};
}
int attackMoves;
void move(bdk_class* a){
    if(a->mAction==ACTION_FLY_ATTACK)++attackMoves;
    if(!closing)firstMovement(a);
    else if(a->mAction==ACTION_FLY_ATTACK)a->mAttackPart=2;
    else if(a->mAction==ACTION_KUTI_ATTACK && a->mState==2)a->mAttackPart=1;
}
void bdkBody(bdk_class* a,bool first){
    if(first)bdkPose.mark(a);
    col_set(a);
}
int dComIfG_Bgsp(){return 0;}
void BdkExe_setGroundUpY(...){}
void kamen_break_move(bdk_class*){}
void my_effect_move(bdk_class*){}
void obj_move(bdk_class*){}
void kankyo_cont(bdk_class*){}
#include "bdkExecute.inc"
    (void)player;
    i_this->mAttackPart=0;
    return TRUE;
}
void checkBdkHits(){
    attack=9;
    for(bool early:{true,false})for(int stage:{0,3,-1}){
        bdk_class b;
        b.mTowerBattle=stage<0;
        b.mMaskBreakStage=std::max(stage,0);
        b.mAttackPart=2;
        b.mHeadTgSph.hit=early;
        int before=events;
        step(false);daBdk_Execute(&b);
        assert(events==before && b.mAction==ACTION_FLY_ATTACK);
        if(early)assert(!b.mHeadTgSph.hit && b.health==20 && !b.mAttackPart);
        b.mHeadTgSph.hit=true; // replacement impact cannot spend the same cooldown
        step(true);daBdk_Execute(&b);
        assert(events==before+(stage>=0) && b.mStts.calls==2 && b.health==20);
        if(stage==3)assert(b.mAction==ACTION_KAMEN_DEMO && b.mMaskBreakStage==3);
        if(stage==0)assert(b.mMaskBreakStage==1 && b.mTimers[2]==15);
        if(stage==-1)assert(b.mAction==ACTION_T_DOWN && b.mDamageTimer==30);
    }
    assert(shocks==6);
    for(int type:{1,4,9})for(bool early:{true,false}){
        attack=type;
        bdk_class b;
        b.mMaskBreakStage=4;b.mAction=ACTION_KUTI_ATTACK;b.mAttackPart=1;
        b.mTosakaTgSph.hit=early;
        step(false);daBdk_Execute(&b);
        assert(b.health==8-early);
        b.mTosakaTgSph.hit=true;
        step(true);daBdk_Execute(&b);
        assert(b.mState==10 && b.health==7 && b.mHitCount==1);
        assert(b.mDamageTimer==(type==1?3:type==4?6:12));
    }
    assert(hits==6);
    bdk_class b;
    b.mMaskBreakStage=4;b.mTosakaTgSph.hit=true;b.health=1;
    step(false);daBdk_Execute(&b);
    assert(b.health==0 && !pauseClock && b.mAction!=ACTION_END);
    step(true);daBdk_Execute(&b);
    assert(b.mAction==ACTION_END && pauseClock==8 && hits==7);
}
void checkBdkCommit(){
    // Supply a brief hit or repeat the contact through the transition.
    enum Gap {FrozenClose,FrozenPair,LiveClose,LivePair,StoppedClose,FullStep};
    unsigned id=100;
    for(auto gap:{FrozenClose,FrozenPair,LiveClose,LivePair,StoppedClose,FullStep})
    for(int stage:{-1,0,3,4})for(bool repeat:{false,true}){
        bdk_class b;
        b.mBsPcId=++id;
        const bool lethal=stage==4,tower=stage<0;
        b.mTowerBattle=tower;
        b.mMaskBreakStage=std::max(stage,0);
        if(stage==3 && !repeat){b.mAction=ACTION_KUTI_ATTACK;b.mState=2;}
        const int original=b.mAction;
        b.health=1;
        b.current.pos.y=9810;
        b.mEff[39].mType=2;
        auto& target=lethal?b.mTosakaTgSph:b.mHeadTgSph;
        linkActor.mCutType=0x12;linkActor.mHammerHitTimer=0;
        attack=lethal?1:9;
        pauseClock=events=shocks=hits=stops=lastSounds=breakSounds=attackMoves=0;
        anim.elapsed=0;
        auto check=[&](bool ok,const char* what){
            hybridCheck("helmaroc-commit",ok,"stage=%d gap=%d repeat=%d %s",stage,int(gap),repeat,what);
        };
        auto run=[&](bool close){
            target.hit=repeat || !b.mStts.calls;
            step(close);daBdk_Execute(&b);
            check(!b.mFootAtStarted && !(b.mFootCCSph[0].mObjAt.mSPrm&1) &&
                  !(b.mFootCCSph[1].mObjAt.mSPrm&1) && b.mHeadAtSph.mSph.pos.y==-10000,
                  "outgoing hit after interruption");
            check(!lethal || !attackMoves,"dead boss still runs attack");
            check(hits==lethal && shocks==!lethal && b.health==(lethal?0:20),"initial hit or duplicate");
        };
        run(false);
        check(!target.hit && (lethal || (linkActor.mHammerHitTimer==4000 && linkActor.mHammerHitMode==11)),
              "hit consumption or hammer response");
        if(gap==StoppedClose){
            l_HIO.mStopMove=true; run(true); l_HIO.mStopMove=false;
        } else if(gap!=FullStep){
            step(true);
            fork60::hit_clock::finishStep(gap==FrozenClose || gap==FrozenPair);
            if(gap==FrozenPair || gap==LivePair){
                step(false);fork60::hit_clock::finishStep(gap==FrozenPair);
            }
        }
        if(gap==FrozenClose || gap==LiveClose || gap==StoppedClose)run(false);
        check(!events && !pauseClock && !stops && !breakSounds && b.mAction==original,
              "advanced before eligible close");
        if(gap==FullStep)count=1;
        run(true);count=2;
        check(anim.elapsed==(gap==FrozenPair?1.f:1.5f),
              "animation duration");
        const int spent=gap==FrozenPair?0:1;
        check(b.mDamageTimer==(lethal?3:stage==3?12:30)-spent &&
              b.mMaskShakeTimer==(stage<3?10-spent:0) && b.mTosakaHitTimer==(lethal?30-spent:0),
              "timer changed phase or restarted");
        if(lethal)check(b.mAction==ACTION_END && b.mState==2 && b.mDemoMode==100 && b.mFinalHitHigh &&
                        !b.mEff[39].mType && pauseClock==8 && (b.actor_status&0x4000),"death missed");
        if(tower)check(b.mAction==ACTION_T_DOWN && !b.mState,"tower knockdown missed");
        if(stage==3)check(b.mAction==ACTION_KAMEN_DEMO && !b.mState && b.mMaskBreakStage==3,"mask demo missed");
        if(!stage)check(b.mMaskBreakStage==1 && b.mTimers[2]==15,"stage missed");
        pauseClock=0;
        if(lethal || stage==3 || tower){b.mDamageTimer=0;run(false);run(true);}
        check(events==(!lethal && !tower) && breakSounds==(stage==3) && stops==(tower || lethal) &&
              lastSounds==stops && !pauseClock,"event count or replay");
    }
    // Replace the actor at the same address, reset the fight, or cancel
    // the lethal state. Restoring old fields must not resurrect an event.
    for(bool lethal:{false,true})for(int cancel:{0,1,2,3,4,5}){
        bdk_class b;
        b.mBsPcId=++id;b.mMaskBreakStage=lethal?4:3;b.health=1;
        attack=9;events=stops=pauseClock=0;
        (lethal?b.mTosakaTgSph:b.mHeadTgSph).hit=true;
        step(false);daBdk_Execute(&b);
        if(!cancel)++b.mBsPcId;
        if(cancel==1)b.mAction=ACTION_START;
        if(cancel==2){if(lethal)b.health=5;else b.mMaskBreakStage=0;}
        if(cancel==3)b.mTowerBattle=1;
        if(cancel==5)b.mAction=0x6e; // after the fight
        bdk_class replacement=b;
        step(true);daBdk_Execute(cancel==4?&replacement:&b);
        b.mTowerBattle=0;
        b.mBsPcId=id;b.mAction=ACTION_FLY_ATTACK;b.mMaskBreakStage=lethal?4:3;b.health=lethal?0:20;
        step(false);daBdk_Execute(&b);step(true);daBdk_Execute(&b);
        hybridCheck("helmaroc-cancel",!events && !stops && !pauseClock,"lethal=%d cancel=%d",lethal,cancel);
    }
    // A fresh lethal hit on close must cancel the outgoing attack
    // immediately even when the prior midpoint could attack normally.
    bdk_class late;
    late.mBsPcId=++id;late.mMaskBreakStage=4;late.health=1;
    hits=stops=pauseClock=0;
    step(false);daBdk_Execute(&late);
    hybridCheck("helmaroc-commit",late.mFootAtStarted && late.health==1,"unopposed dive inactive");
    late.mTosakaTgSph.hit=true;
    step(true);daBdk_Execute(&late);
    hybridCheck("helmaroc-commit",!late.mFootAtStarted && !late.health && late.mAction==ACTION_END &&
                !late.mState && hits==1 && stops==1 && pauseClock==8,"late death or foot interruption");
    linkActor.mCutType=0;
}
void checkBdkTiming(){
    unsigned id=200;
    anim.t=10;
    for(bool late:{false,true})for(int stopped:{0,1,2})for(int duration:{3,6,12,20,30}){
        bdk_class b;
        b.mBsPcId=++id;
        const bool mask=duration==30;
        b.mMaskBreakStage=mask?0:4;
        if(duration==20){b.mAction=ACTION_KUTI_ATTACK;b.mHitCount=5;}
        attack=duration==3?1:duration==6?4:9;
        hits=shocks=events=0;
        auto& s=mask?b.mHeadTgSph:b.mTosakaTgSph;
        bool close=late;
        if(late){step(false);daBdk_Execute(&b);}
        // Drive the actual timer consumers. A frozen turn changes physical
        // parity only. A fresh contact one half before expiry must fail.
        for(int n=0;n<=duration*2;++n){
            if(n==1)for(int j=0;j<stopped;++j){
                close=!close;step(close);fork60::hit_clock::finishStep(true);
            }
            s.hit=!n || n>=2*duration-1;
            step(close);daBdk_Execute(&b);
            const bool expired=n==2*duration;
            const int remaining=duration-n/2;
            bool ok=hits+shocks==1+expired && b.health==(mask?20:7-expired);
            if(!expired){
                ok=ok && b.mDamageTimer==remaining &&
                   b.mTosakaHitTimer==(mask?0:30-n/2) &&
                   b.mMaskShakeTimer==(mask?std::max(0,10-n/2):0);
                if(duration==20 && !stopped && close)ok=ok && b.mTimers[2]==std::max(0,10-n/2);
            }
            hybridCheck("helmaroc-timing",ok,"late=%d stopped=%d duration=%d step=%d timer=%d",
                        late,stopped,duration,n,b.mDamageTimer);
            close=!close;
        }
        if(close){s.hit=false;step(true);daBdk_Execute(&b);}
        if(mask)hybridCheck("helmaroc-timing",events==2 && b.mMaskBreakStage==2,"re-entry lost");
    }
    bdk_class b;
    b.mBsPcId=++id;
    anim.elapsed=0;l_HIO.mStopMove=true;
    step(false);daBdk_Execute(&b);
    l_HIO.mStopMove=false;
    step(true);daBdk_Execute(&b);
    hybridCheck("helmaroc-timing",anim.elapsed==1.f,"pose without playback shortened close");
    for(bool late:{false,true}){
        b={};b.mBsPcId=++id;
        b.mMaskBreakStage=3;b.mHeadPos.y=10000;
        shocks=events=0;attack=9;b.mHeadTgSph.hit=true;
        step(late);daBdk_Execute(&b);
        if(!late){step(true);daBdk_Execute(&b);}
        hybridCheck("helmaroc-timing",!shocks && !events && b.mMaskBreakStage==3 && b.mDamageTimer==12,
                    "hammer accepted at height limit");
    }
}
namespace gohdan {
enum { Type_HEAD_e, ACTION_FLY_e,ACTION_DAMAGE_e,ACTION_HEAD_DAMAGE_e,ACTION_SLEEP_e,ACTION_HEAD_HUKKI_e,
       ACTION_DOWN_ATTACK_e=10,ACTION_BEAM_ATTACK_e,ACTION_PAA_ATTACK_e,ACTION_HARAI_ATTACK_e,
       ACTION_KUMI_ATTACK_e,JA_SE_CM_BST_EYE_HIT };
using dCcD_Sph=Sphere;
struct bst_class:fopAc_ac_c {
    int mBstPartType{},mDamage{},mActionType=ACTION_DOWN_ATTACK_e,mRoomState{},mEyeHealth[2]{1,1};
    int mState{},mDamageTimer{},mTimers[5]{},mHurtRecoilAngle1{},mHurtRecoilAngle2{},mHeadHurtAngle{};
    int mDownAttackYaw{},mFacingDir{},mProcName=0x126;
    unsigned mBombId{};
    cXyz mMoveParam,mTargetPos;
    float mBodyOffsetX{},mBodyOffsetY{},mBodyOffsetZ{},mHeadHurtSpeed{};
    Sphere mHeadHurtCyl,mHandHurtCyl,mFingerSphs[19],mEyeSphs[2];
    bool attacking=true,solid=true;
    struct {int __vtbl_gstts; cXyz m_cc_move;} mStts;
};
struct dComIfG_inf_c {struct {struct {unsigned mpPlayer;} mPlayerInfo[1];} play;} world;
void* BstBase_dComIfGp_get(){return &world;}
unsigned bstBasePointerWord(unsigned v){return v;}
template<class T>T* bstBaseAddress(u32 a){return static_cast<T*>(gabi::ptrs.at(a));}
bst_class* bstBaseActor(u32 a){return bstBaseAddress<bst_class>(a);}
auto bstMoveActor(u32 a){return bstBaseActor(a);}
struct {u32 hand[2];} actors;
auto& bstBaseGlobals(){return actors;}
struct {float mTwo=2,mZero=0,mRecoilCutoff=1,mRecoilDecay=6,mPositionChaseRatio=.1f;} params;
auto& bstMoveConstants(){return params;}
struct {float mRegF[20]{};} regs;
auto& bstMoveTuning(){return regs;}
struct BstBaseHitInfo {unsigned mWord[7];};
int contacts{},sounds{}; bool facing=true;
void BstBase_statusMove(...){}
void BstBase_hitSound(...){++sounds;}
bool BstBase_checkTargetHit(Sphere* s){return s->hit;}
unsigned BstBase_getTargetHit(Sphere* s){return gabi::ea(&s->source);}
float bstBaseSeventy(){return 70;}
bool player_way_check(...){return facing;}
int BstBase_attackCheck(bst_class* b,BstBaseHitInfo*){--b->health;++contacts;return 1;}
void bstDamageSound(...){}
void bstDamageParticles(...){}
void bstDamageRecoil(u32 id,u32,int duration,float force,float,bool){
    bstBaseActor(id)->mHeadHurtSpeed=force;bstBaseActor(id)->mHeadHurtAngle=duration;
}
void set_hand_AT(bst_class* a,int on){a->attacking=on;}
void set_hand_CO(bst_class* a,int on){a->solid=on;}
#include "bstDamage.inc"
void BstMove_damageCheck(bst_class* a){damage_check(a);}
struct {unsigned mpGObjInf,mpActor;} co;
auto bstMoveCollisionObject(u32){return &co;}
auto bstMoveCollisionInfo(u32){return &co;}
bool BstMove_checkCoHit(Sphere* s){return s->co;}
unsigned BstMove_getCoHitObject(...){return 1;}
int rest=20,carries{};bool exploding=false;
unsigned bstMoveOpaque(unsigned id){return id;}
bool BstMove_bombCheckExplode(...){return exploding;}
int BstMove_bombGetRestTime(...){return rest;}
void BstMove_bombSetCarry(...){++carries;}
void BstMove_bombSetNoHit(...){}
void BstMove_bombChangeState(...){}
void BstMove_bombSetRestTime(u32,int r){rest=r;}
#include "catch.inc"
u32 bstMoveCalcMatrix(){return 0;}
void BstMove_rotateY(...){}
void BstMove_rotateXMultiply(...){}
void BstMove_transformVector(cXyz* a,cXyz* b){*b=*a;}
void BstMove_vectorAdd(cXyz* a,cXyz* b,cXyz* out){PSVECAdd(a,b,out);}
void BstMove_approachZero(float* p,float r,float lim){cLib_addCalc2(p,0,r,lim);}
void BstMove_setHandAt(bst_class* b,int n){set_hand_AT(b,n);}
void BstMove_setHandCo(bst_class* b,int n){set_hand_CO(b,n);}
void fly(...){std::abort();}
void BstMove_moveFly(...){std::abort();}
void BstMove_beamAttack(...){std::abort();}
void BstMove_haraiAttack(...){std::abort();}
void BstMove_paaAttack(...){std::abort();}
void BstMove_kumiAttack(...){std::abort();}
void BstMove_approach(float* p,float t,float r,float s){cLib_addCalc2(p,t,r,s);}
void BstMove_approachAngle(...){}
void bstDownApproach(...){}
unsigned bstHeldBomb(...){return co.mpActor;}
fork60::tower::Sample bstPull{};
u32 bstPullId;
void bstHoldBomb(...){}
void bstPullBomb(...){}
#include "bstFirst.inc"
void check(){
    for(int part:{1,2}){
        bst_class a,b;
        a.mBstPartType=part;
        actors.hand[2-part]=gabi::ea(&b);
        a.mHandHurtCyl.hit=true;a.mFingerSphs[18].hit=true;
        step(false);auto& stroke=bstStrokes[part];bstFirst(&a,stroke);
        assert(a.health==7 && a.mState==10 && a.mActionType==ACTION_DAMAGE_e);
        assert(!a.attacking && !b.attacking && !b.solid && b.mActionType==ACTION_FLY_e);
        assert(!a.mHandHurtCyl.hit && !a.mFingerSphs[18].hit && a.mDamageTimer==7);
        assert(a.current.pos.z==35 && a.mHeadHurtSpeed==67 && stroke.reacted);
        step(true);assert(stroke.resume(&a,a.mActionType,a.mDamage,a.mMoveParam.y));
        damage_check(&a);stroke.finish(&a);bstStepRecoil(&a,stroke,false,true,false);
        assert(a.current.pos.z==70 && a.mHeadHurtSpeed==64 && a.health==7);
    }
    assert(contacts==2 && sounds==2);
    // A closing eye hit starts the same 70,64,... impulse train half a
    // native tick later. The oracle sums the discrete launch velocities.
    bst_class late;
    auto& path=bstStrokes[0];
    step(false);bstFirst(&late,path);
    step(true);assert(path.resume(&late,late.mActionType,late.mDamage,late.mMoveParam.y));
    late.mEyeSphs[1].hit=true;damage_check(&late);path.finish(&late);
    bstStepRecoil(&late,path,false,true,true);
    assert(late.current.pos.z==35 && late.mHeadHurtSpeed==67);
    float expected=0;
    for(int v=70;v>1;v-=6) {
        step(false);bstFirst(&late,path);
        expected+=v;
        assert(late.current.pos.z==expected && late.mHeadHurtSpeed==std::max(0,v-6));
        step(true);assert(path.resume(&late,late.mActionType,late.mDamage,late.mMoveParam.y));
        path.finish(&late);bstStepRecoil(&late,path,false,true,false);
        assert(late.current.pos.z==expected+.5f*std::max(0,v-6));
    }
    bst_class h;
    h.mEyeSphs[0].hit=h.mEyeSphs[1].hit=true;
    step(false);bstFirst(&h,bstStrokes[0]);
    assert(!h.mEyeHealth[0] && h.mEyeHealth[1]==1 && !h.mEyeSphs[1].hit);
    h.mState=0;h.mEyeSphs[1].hit=true;step(true);damage_check(&h);
    assert(h.mActionType==ACTION_HEAD_DAMAGE_e && !h.mEyeHealth[1]);
    bst_class slam;
    slam.mBstPartType=1; slam.mDamage=3; slam.mTimers[0]=1;
    slam.current.pos.y=600; slam.speed.y=12; slam.mStts.m_cc_move.z=6;
    step(false);bstFirst(&slam,bstStrokes[1]);
    assert(!slam.attacking && slam.mTimers[0]==1 && slam.current.pos.y==613.5f);
    assert(slam.speed.y==-18 && slam.current.pos.z==6 && !slam.mStts.m_cc_move.z);
    slam.mTimers[0]=0;bstFirst(&slam,bstStrokes[1]);assert(slam.attacking);
    bst_class reject;
    reject.mEyeSphs[0].hit=true;facing=false;damage_check(&reject);facing=true;
    assert(reject.mState==10 && reject.mEyeHealth[0]==1);
    bst_class bomb;
    h.mDamage=3;h.mHandHurtCyl.co=true;co={1,gabi::ea(&bomb)};
    rest=1;assert(!bstCatchBomb(&h));rest=20;exploding=true;assert(!bstCatchBomb(&h));
    exploding=false;bomb.mProcName=4;assert(!bstCatchBomb(&h));bomb.mProcName=0x126;
    step(false);bstFirst(&h,bstStrokes[0]);
    assert(h.mDamage==4 && h.mBombId==bomb.mBsPcId && h.mTimers[0]==10 && carries==1 && rest==200);
}
}
namespace gabi {
template<class T> T* at(unsigned p){return static_cast<T*>(ptrs.at(p));}
}
int rolls;
float cM_rndF(float n){assert(closing);++rolls;return .5f*n;}
float cM_rndFX(float n){assert(closing);++rolls;return .25f*n;}
constexpr int JA_SE_CM_MAGBALL_BOUND=0;
auto& BdkExe_maskAngles(bdk_class* a){return a->angles;}
#include "pieces.inc"

void checkPieces(){
    bdk_class b;
    dCcD_Stts status;
    linkActor.current.pos={0,0,0};
    linkActor.shape_angle.y=500;
    for(bool early:{false,true}) {
        for(int type:{1,9,8}) {
            b={};rolls=0;attack=type;
            b.mMaskPiecePos[1].z=10;
            auto& s=b.mMaskPieceSph[1];
            auto& v=b.mMaskPieceSpeed[1];
            s.hit=true;
            step(!early);maskContact(&b,1,early);
            assert(!s.hit);
            if(early){
                assert(!rolls);
                if(type==8)assert(b.mMaskPieceSlideSpeed[1]==7 && b.mMaskPieceSlideYaw[1]==500);
                else assert(v.y==(type==1?5:30) && v.z==(type==1?5:10));
                step(true);
                linkActor.shape_angle.y=-100;
                s.center.z=30; // a replacement object cannot steer the saved impulse
                assert(maskDecision(&b,1));
                linkActor.shape_angle.y=500;
            }
            assert(!maskDecision(&b,1));
            if(type==8)assert(rolls==3 && b.mMaskPieceSlideSpeed[1]==8 && b.mMaskPieceSlideYaw[1]==1000);
            else assert(rolls==(type==1?2:4) && v.y==(type==1?7.5f:35.f) && v.z==(type==1?7.5f:12.5f));
        }
        for(bool fast:{true,false}){
            b={};rolls=0;
            auto& e=b.mEff[39];
            e.mSpeedF=fast?6.f:2.f;e.mPos.z=20;
            e.mSph.hit=true;e.mSph.source.mStts=&status;
            step(!early);featherContact(&b,&e,early);assert(!e.mSph.hit);
            if(early){
                assert(rolls==0 && e.mBlowTimer==30 && e.mSpeedF==(fast?6:10));
                ++e.mFrameCounter;step(true);
                e.mSph.source.mStts=nullptr;
                assert(featherDecision(&b,&e));
            }
            assert(!featherDecision(&b,&e) && rolls==(fast?3:6) && e.mBlowTimer==45);
            if(!fast)assert(e.mSpeedF==12.5f && e.mSpeedY==12.5f && e.mAngle.y==1000);
            if(early) for(int n=1;n<=89;++n){
                step(n%2==0);
                assert(featherKicks[39].cooldown.tick(&b,e.mBlowTimer,!closing));
                assert(e.mBlowTimer==45-(n+1)/2);
            }
        }
    }
    b={};rolls=0;
    auto& e=b.mEff[1];e.mSph.source.mStts=&status;e.mSph.hit=true;
    step(false);featherContact(&b,&e,true);
    step(true);++e.mFrameCounter;--e.mLifeTimer;
    assert(!featherDecision(&b,&e) && !rolls);
    step(false);b.mMaskPieceSph[0].hit=true;maskContact(&b,0,true);
    step(true);++b.mBsPcId;assert(!maskDecision(&b,0) && !rolls);
}
float cM_scos(int f){return std::cos(f*unit);}
#include "crest.inc"
void checkCrest(){
    for(int delta:{1,2}) {
        bdk_class a{};
        BdkCrest cmd{};
        step(true);
        a.mTosakaSwingOn=1;
        a.mTosakaYaw=32760; a.mTosakaRoll=200;
        a.mTosakaPhase=32767;
        cmd.begin(&a); cmd.amp=1500;
        a.mTosakaYaw=-32756; a.mTosakaRoll=101;
        a.mTosakaPhase=s16(32767+delta);
        a.mTosakaWobbleRollB=132;
        cmd.commit(&a);
        step(false);
        ++a.mBsPcId; assert(!cmd.advance(&a)); --a.mBsPcId;
        a.mTosakaSwingOn=0; assert(!cmd.advance(&a)); a.mTosakaSwingOn=1;
        a.mTosakaYaw=1; assert(!cmd.advance(&a)); a.mTosakaYaw=-32756;
        assert(cmd.advance(&a));
        assert(a.mTosakaYaw==-32766 && a.mTosakaRoll==151);
        double phase=32767+delta*.5;
        assert(a.mTosakaWobbleRollB==int(std::cos(phase*1200*unit)*1500));
        assert(a.mTosakaWobbleYawA==int(std::cos(phase*1500*unit)*1500));
        cmd.finish(&a);
        assert(a.mTosakaYaw==-32756 && a.mTosakaRoll==101 && a.mTosakaWobbleRollB==132);
        step(true); assert(!cmd.advance(&a));
    }
}
int main(){
    checkCrest();checkPieces();gohdan::check();checkBdkHits();checkBdkCommit();checkBdkTiming();
    checkFlight();checkBomb();checkPlayerCannon();clocks();
    if(hybridResults())return 1;
    std::puts("Tower behavior passed");
}
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
