// Gohma actors against an in-memory BG registry and controlled peg geometry.
#include <cassert>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
using u32=unsigned; using s32=int; using u8=unsigned char;
using s16=short; using BOOL=int; using f32=float;
using s8=signed char;
constexpr int TRUE=1;
unsigned pass=1, phase=1, steps=2, stamp=0;
std::unordered_map<u32,u32> tags, words;
std::unordered_map<u32,void*> matrices;
namespace gabi {
unsigned ea(const void* p){return unsigned(reinterpret_cast<uintptr_t>(p));}
template<class T> T load(u32 a){return T(words.at(a));}
template<class T> T* at(u32 a){return static_cast<T*>(matrices.at(a));}
template<class T> struct Local {
    T v{};
    T* get(){return &v;}
    T* operator->(){return &v;}
    operator T*(){return &v;}
};
auto guest_fn(const void* fn){return fn;}
int ftoi(float x){return int(x);}
float fmadds(float a,float b,float c){return std::fma(a,b,c);}
}
namespace t60 {
bool first_step(){return phase==1;}
bool tick30(){return phase==::steps;}
unsigned steps(){return ::steps;}
float dt(){return 1.f/::steps;}
}
void step(unsigned p,unsigned m=1,unsigned n=2){
    phase=p; pass=m; steps=n; if(m!=2)++stamp;
}
unsigned t60_step_counter(){return stamp;}
bool held=false;
bool t60_held(unsigned){return held;}
void wwhd_t60_latch_set(u32 k,u32 v){tags[k]=v;}
bool wwhd_t60_latch_pending(u32 k,u32 v){
    if(!tags.count(k))return false;
    if(tags.at(k)==v)return true;
    tags.erase(k);return false;
}
#define GABI_GAME_BUILD 1
#define GABI_T60 1
#include "d/fork_hybrid.h"
extern "C" unsigned wwhd_fork_hybrid(){return pass;}
struct cXyz {float x{},y{},z{}; void set(float a,float b,float c){x=a;y=b;z=c;}};
struct Ang {s16 x{},y{},z{};};
struct Mtx34 {float m[3][4]{};} stack;
struct dBgW {
    bool used=true;
    int moves{};
    Mtx34* base{};
    Mtx34 old{},current{};
    bool ChkUsed(){return used;}
    void Move(){
        assert(used);
        ++moves;
        old=current;
        current=*base;
        const auto w=gabi::ea(this);
        words[w+8]=gabi::ea(base);words[w+0x6c]=1;words[w+0xa8]=0x024ee658;
        matrices[w+0x3c]=&current;
        matrices[w+0x0c]=&old;
    }
};
template<class T> struct Ptr {
    T* p{};
    T* get(){return p;}
    T* operator->(){return p;}
    operator T*(){return p;}
};
struct fopAc_ac_c {
    unsigned mBsPcId=7, params=0x511;
    struct {cXyz pos;Ang angle;} current,home;
    cXyz speed{},scale{1,1,1};
    Ang shape_angle{};
    int actor_status{},health{};
};
struct Dr2Btd:fopAc_ac_c {
    int mRockHitState{},mDemoCamMode{},mGohmaState{},mAction{};
    int mTimers[2]{},mCrackStage{};float mWaveRadius{};
    cXyz mJointPos[9]{};
} boss;
using BitaBossHD=Dr2Btd;
using BtdDamageViewHD=Dr2Btd;
auto* btd=&boss;
enum {DR2_ROCK_ATTACHED=0,DR2_ROCK_FALL=1,DR2_ROCK_RIDE_GOHMA=2,DR2_ROCK_RISE,DR2_ROCK_RETURN,JA_SE_CM_BTD_ROCK_HIT,JA_SE_CV_BTD_DMG_ROCK};
struct dr2_class:fopAc_ac_c {
    int mShakeStepTimer{},mTailState{},mBrokenRockRate{},mBrokenRockTimer{},mBrokenRockState{};
    s16 mRockShakeAngleZ{};
    int mRockReturnWait{};
    float mRockRideOffsetY{},mRockShakeOffsetY{};
    Ang mRockAngle{};
    int mPhase{},mSmokeCb{};
    struct {void remove(){}} mDripCb;
    int mRockState{},mTimers[5]{},mFloorBroken{},mRockFallTimer{};
    unsigned mKuiId=43;
    fopAc_ac_c* mpBtd=&boss;
    cXyz mRockPos{};
    Ptr<dBgW> mpBgW1,mpBgW2;
    Mtx34 mFloorMtx,mBrokenFloorMtx;
    int mpFloorModel{},mpBrokenFloorModel{},mpFloorBtk{},mpBrokenFloorBtk{},mpBrokenFloorBrk{};
};
using himo2_dr_c=dr2_class;
enum {HIMO2_DEMO_REQUEST=-1,HIMO2_DEMO_JUMP=6,HIMO2_DEMO_RESET=7,HIMO2_HOOKED=10,
      HIMO2_REBOUND,HIMO2_MAX_LENGTH,JA_SE_LK_ROPE_MAXLENGTH,dEvtCnd_UNK2_e,fpcNm_KUI_e=0xfa};
struct Player:fopAc_ac_c { enum {daPyRFlg0_ROPE_JUMP_LAND=0x200}; unsigned mResetFlg0{}; };
using daPy_py_c=Player;
struct himo2_class:fopAc_ac_c {
    float mHandDist{},mSagY{};
    cXyz mHangPos;
    fopAc_ac_c* mpTarget{};
    int mDemoState{},mState{},mStateTimer{},mHitWait{},mDemoTimer{},mHideTimer{},mCancelWait{};
    int mRootSegment{},mWrapDrawMode{},mParameters{};
    cXyz mTargetPos{};
    float speedF=50,mCamFovyTarget{};
    struct {bool ChkAtHit(){return false;}} mSph;
    struct {bool checkCommandDemoAccrpt(){return false;} void onCondition(int){}} eventInfo;
};
float t60_set_dt(float){return t60::dt();}
void t60py_swap_begin(){}
void t60py_swap_end(){}
namespace t60w {template<class M> void morfPictureCalc(M*){}}
#include "d/actor/d_a_bmd_btd_hybrid.h"
uint32_t wwhd_fork_hit_stop_steps=0;
#include "d/actor/d_a_dr2_hybrid.h"
#include "d/actor/d_a_himo2_hybrid.h"
fork60::gohma::Fall dr2Fall{};
fork60::tail::Jump tailJump{};
fork60::tail::Aim tailAim{};
struct {
    int rng{},burn{},crack{},particles{},deletes{},releases{},anim{},targets{},sounds{},shocks{},damage{},orders{},caught{};
} calls;
namespace t60w {
template<class A>struct Guard {
    bool skip=!t60::tick30(),model=false;
    Guard(A*,int){}
};
}
namespace bita_t60 {int ops(){return 0;}}
namespace dr2_t60 {int ops(){return 0;}}
float REG0_F(int){return 0;}
void seStartCurrent(fopAc_ac_c*,int,bool){++calls.sounds;}
void StartShock_reg(int,int,cXyz*){++calls.shocks;}
void monsSeStart(Dr2Btd*,int){++calls.damage;}
void eff_off(Dr2Btd*){}
struct World {
    void Release(dBgW* w){assert(w->used);w->used=false;++calls.releases;}
} world;
using dBgS=World;
World* dComIfG_Bgsp(){return &world;}
void cBgS_Release(World* w,dBgW* mesh){w->Release(mesh);}
void dBgW_Move(dBgW* mesh){mesh->Move();}
bool cleared=false;
bool dComIfGs_isStageBossEnemy(){return cleared;}
template<class T> using be=T;
const char* dComIfGp_getStartStageName(){return "M_DragB";}
void anm_setFrame_hd(int,float,bool){}
void dr2_playAnimation(int){++calls.anim;}
void J3DModel_setBaseTRMtx(int,Mtx34*){}
void dr2_scale(Mtx34* s,float x,float y,float z){s->m[0][0]=x;s->m[1][1]=y;s->m[2][2]=z;}
void MtxTrans(float x,float y,float z,bool){
    stack={};dr2_scale(&stack,1,1,1);stack.m[0][3]=x;stack.m[1][3]=y;stack.m[2][3]=z;
}
Mtx34* calc_mtx(){return &stack;}
void dr2_concat(Mtx34* s,Mtx34*,Mtx34* out){*out=*s;}
void PSMTXCopy(Mtx34* s,Mtx34* out){*out=*s;}
enum {AT_TYPE_FIRE=0x200,JA_SE_OBJ_BTD_BOARD_BURN,JA_SE_OBJ_BTD_BOARD_BRK,
      dPa_name_ID_AK_SN_BTDBURNEDBOARD00,dPa_name_ID_AK_SN_BTDBURNEDBOARD01,fopAcStts_UNK4000_e};
struct dCcD_GObjInf {int mAtType=AT_TYPE_FIRE;} fire;
struct bita_class:fopAc_ac_c {
    enum {MODE_NORMAL,MODE_DEAD};
    int mType{},mMode{},mSub{},mTimer{},field_0x2a7{},mPhs{};
    void* heap=this;
    dBgW* mpBgW{};
    Mtx34 mMtx;
    struct {
        bool hit=false;
        bool ChkTgHit(){return hit;}
        bool detached=false;
        dCcD_GObjInf* GetTgHitObj(){return detached?nullptr:&fire;}
        void SetC(cXyz*){}void SetH(float){}void SetR(float){}
    } mCyl;
};
struct BitaCameraHD {cXyz mEye;} camera;
struct BitaPlayHD {BitaCameraHD* mCamera=&camera;} play;
struct {struct {struct {struct {int mLife=1;} mPlayerStatusA;} mPlayer;} mSavedata;} save;
auto* dComIfGs_info(){return &save;}
void* dComIfGp_get(){return &play;}
void cXyz_mi(cXyz* a,cXyz* d,cXyz* b){d->set(a->x-b->x,a->y-b->y,a->z-b->z);}
float PSVECSquareMag(cXyz* v){return v->x*v->x+v->y*v->y+v->z*v->z;}
float std_sqrtf(float f){return std::sqrt(f);}
void fopAcM_delete(bita_class*){++calls.deletes;}
float cM_rndF(float){++calls.rng;return 2;}
void fopAcM_seStartCurrent(bita_class*,int sound,int){
    if(sound==JA_SE_OBJ_BTD_BOARD_BURN)++calls.burn;else ++calls.crack;
}
void dComIfGp_particle_set(int,cXyz*,Ang*){++calls.particles;}
void b_a_sub(){}
void* fpcM_Search(const void*,bita_class*){return btd;}
void base_mtx_set(bita_class* a){const auto p=a->current.pos;MtxTrans(p.x,p.y,p.z,false);}
void cMtx_YrotS(Mtx34*,int){}void cMtx_XrotM(Mtx34*,int){}
void MtxPosition(cXyz* a,cXyz* b){*b=*a;}
void PSVECAdd(cXyz* a,cXyz* b,cXyz* d){d->set(a->x+b->x,a->y+b->y,a->z+b->z);}
void dComIfG_Ccsp_Set(void*){++calls.targets;}
void dComIfG_resDelete(int*,const char*){}
struct {int mNo{},mDebugBreak{},mDebugNoBreak{};} l_HIO;
void mDoHIO_deleteChild(int){}
void dr2_removeSmoke(int*){}
void mDoAud_seDeleteObject(cXyz*){}
void s_a_d_sub(){}
fopAc_ac_c* liveBoss=&boss;
void* fpcM_Search(const void*,dr2_class*){return liveBoss;}
unsigned s_himo2CatchStep=~0u;
int s_himo2MoveStep;
float himo2_stepShare(int){return 0;}
dr2_class* himo2_dr;
auto* himo2_btd=&boss;
struct {struct {float mFloatRegs[20]{};s16 mShortRegs[20]{};}mChild[19];} l_himo2Regs;
fopAc_ac_c peg;
int fpcM_GetName(fopAc_ac_c*){return fpcNm_KUI_e;}
unsigned fopAcM_GetParam(fopAc_ac_c* a){return a->params;}
fopAc_ac_c* mv_searchByID(u32 id){return id==peg.mBsPcId?&peg:nullptr;}
bool himo2_perFrame(){return t60::tick30();}
int cM_atan2s(float,float){return 0;}
int pitch;
void mDoMtx_YrotS(Mtx34*,int){}void mDoMtx_XrotM(Mtx34*,int x){pitch=x;}
void mv_posMove(himo2_class* a){a->current.pos.z+=a->speedF*t60::dt();}
void mv_pl_pos_add(himo2_class*){}
bool mv_bg_check(himo2_class*){return false;}
bool cancel=false;
bool mv_padTrigX(){return cancel;}bool mv_padTrigY(){return false;}bool mv_padTrigZ(){return false;}
void mv_seStart(himo2_class*,int){}
void btd_offStatus4000(){++calls.caught;}
void mv_orderPotentialEvent(himo2_class*,int){++calls.orders;}
void cLib_addCalc2(float*,float,float,float){}
enum {HIMO2_WAIT=0,HIMO2_HANG=11,JA_SE_LK_ROPE_UNCOIL,DR2_TAIL_PULLED=1,
      JA_SE_CM_BTD_STN_FALL=30,JA_SE_CM_BTD_ROCK_FALL,dPa_name_ID_AK_ST_BTDSMOKE02};
struct dPa_levelEcallBack {};
void dComIfGs_onEventBit(int){}
void cLib_addCalcAngleS2(s16*,int,int,int){}
void JUT_ASSERT_fail(const char*,int,const char*){std::abort();}
int REG0_S(int){return 0;}
float cM_rndFX(float){++calls.rng;return 0;}
int fopAcM_GetRoomNo(fopAc_ac_c*){return 0;}
void particle_setToon(int,cXyz*,Ang*,void*,int,dPa_levelEcallBack*,int){++calls.particles;}
using btd_class=Dr2Btd;
constexpr int ACT_END=11, ACT_DAMAGE=2;
int reactions=0,stuns=0;
bool stopped;
struct {s16 shorts[6]{};} l_debugRegisters;
void btdActionAnimation(btd_class* a,int i,float f,int loop){
    assert(a==&boss);
    if(i==0x2A){assert(f==3 && !loop); ++reactions;}
    else {assert(i==0x2B && f==1 && loop==2);++stuns;}
}
bool btdActionStopped(int){return stopped;}
void btdActionIncrement(btd_class* a){++a->mGohmaState;}
btd_class* btdActor(unsigned p){assert(p==gabi::ea(&boss));return &boss;}
using u16=unsigned short;
int cracks=0,crackParticles=0;
u16 hibi_eff[]={1,2,3};
void btdActionBodyLevelSound(btd_class* a,int sound){assert(a==&boss && sound==0x582C);++cracks;}
unsigned btdActionParticle(btd_class* a,unsigned id){assert(a==&boss && id>=1 && id<=3);++crackParticles;return id;}
void btdActionParticleMatrix(unsigned,unsigned,int joint){assert(joint==0xA50);}
dr2_class* rockSource=nullptr;
void dr2_a_d_sub(){}
unsigned btdGuest_fpcEx_Search(const void*,unsigned){return gabi::ea(rockSource);}
auto* btdDragon(unsigned){return rockSource;}
void damage(BtdDamageViewHD*);
void btdGuest_damage_check(unsigned){damage(&boss);}
#include "actors.inc"

void bind(fopAc_ac_c& a){words[gabi::ea(&a)+4]=a.mBsPcId;}
bool physical(fopAc_ac_c& a){return fork60::surface_rate::physical(gabi::ea(&a));}
void boards(){
    for(int type:{0,1}){
        calls={};tags.clear();
        bita_class a;dBgW m;a.mpBgW=&m;m.base=&a.mMtx;a.mType=type;bind(a);
        step(1);daBita_Execute(&a);assert(!physical(a));
        step(2);daBita_Execute(&a);assert(physical(a)&&calls.targets==2);
        step(1);assert(physical(a));a.mCyl.hit=true;daBita_Execute(&a);
        assert(physical(a)&&a.mMode==1&&!a.mSub&&m.moves==1&&calls.targets==2&&!calls.rng);
        step(2);daBita_Execute(&a);assert(a.mMode==1&&!calls.rng);
        for(int i=0;i<=90;++i){
            step(1);int before=a.mTimer;daBita_Execute(&a);assert(physical(a)&&a.mTimer==before);
            step(1,2);daBita_Execute(&a);assert(a.mTimer==before);
            step(2);daBita_Execute(&a);
            assert(a.mTimer==i&&calls.rng==1&&calls.burn==(i>=20)&&calls.crack==(i>=88));
            assert(calls.particles==(i>=88)&&calls.deletes==(i==90)&&physical(a)==(i<90));
        }
        daBita_Delete(&a);assert(!physical(a)&&!m.used&&calls.releases==1);
    }
    bita_class a;dBgW m;a.mpBgW=&m;m.base=&a.mMtx;bind(a);
    step(2);daBita_Execute(&a);assert(physical(a));
    m.current.m[0][3]=7;step(1);daBita_Execute(&a);assert(!physical(a));
    boss.mDemoCamMode=100;step(2);daBita_Execute(&a);assert(!physical(a)&&calls.deletes==2);
    boss.mDemoCamMode=0;
    calls={};tags.clear();bita_class c;
    fire.mAtType=1;c.mCyl.hit=true;
    step(1);daBita_Execute(&c);assert(!c.mMode && calls.targets==1);
    fire.mAtType=AT_TYPE_FIRE;c.mCyl.detached=true;
    step(2);daBita_Execute(&c);assert(!c.mMode && calls.targets==2);
    c.mCyl.detached=false;c.mCyl.hit=false;step(1);daBita_Execute(&c);
    c.mCyl.hit=true;step(2);daBita_Execute(&c);assert(c.mMode && !calls.rng && calls.targets==3);
    step(1);daBita_Execute(&c);step(2);daBita_Execute(&c);assert(c.mSub==1 && calls.rng==1);
    c={};c.mCyl.hit=true;boss.mDemoCamMode=100;
    step(1);daBita_Execute(&c);assert(!c.mMode && !calls.deletes);
    boss.mDemoCamMode=0;
    step(1);daBita_Execute(&c);assert(c.mMode && !c.mSub);
    ++c.mBsPcId;step(2);daBita_Execute(&c);assert(c.mSub==1 && calls.rng==2);
}
void floors(){
    calls={};tags.clear();
    dr2_class a;dBgW whole,broken;
    a.mpBgW1.p=&whole;a.mpBgW2.p=&broken;
    whole.base=&a.mFloorMtx;broken.base=&a.mBrokenFloorMtx;bind(a);
    step(2);dragonStep(&a);assert(physical(a)&&whole.used&&calls.anim==1);
    step(1);dragonStep(&a);assert(physical(a)&&whole.moves==1&&calls.anim==1);
    step(2);cleared=true;a.mpBgW2.p=nullptr;dragonStep(&a);
    assert(!physical(a)&&whole.used&&!calls.releases&&whole.moves==1&&whole.base->m[1][3]==0);
    step(1);dragonStep(&a);assert(!physical(a));
    step(2);a.mpBgW2.p=&broken;dragonStep(&a);
    assert(physical(a)&&!whole.used&&broken.used&&calls.releases==1&&calls.anim==5);
    assert(broken.current.m[1][3]==0&&broken.old.m[1][3]==0&&whole.moves==1);
    step(1);dragonStep(&a);assert(physical(a));
    step(2);dragonStep(&a);assert(calls.releases==1);
    words[gabi::ea(&a)+4]++;assert(!physical(a));
    step(2,0);dragonStep(&a);
    daDr2_Delete(&a);assert(calls.releases==2&&!broken.used&&whole.moves==1);
    a.mpBgW1.p=nullptr;a.mpBgW2.p=nullptr;
    step(1);dragonStep(&a);step(2);dragonStep(&a);daDr2_Delete(&a);
    assert(!physical(a)&&calls.releases==2);
    cleared=false;
}
void rock(){
    calls={};boss={};dr2_class a;a.mRockState=DR2_ROCK_FALL;a.mRockPos.y=1000;
    for(int i=0;i<10;++i){
        step(1);dragonStep(&a);
        const double t=i+.5;
        assert(a.mRockPos.y==1000-5*t*(t-1)&&a.speed.y==-10*t);
        step(2);dr2_fall(&a,&boss);
        assert(a.mRockPos.y==1000-5*i*(i+1)&&a.speed.y==-10*(i+1));
    }
    assert(!calls.shocks&&!calls.sounds);
    for(int which:{0,1,2}){
        a.mRockState=DR2_ROCK_FALL;a.mRockPos.y=20;a.speed.y=-20;
        boss.mRockHitState=0;boss.mJointPos[3].y=which==1?12:0;
        step(1);dragonStep(&a);assert(a.mRockPos.y==(which==1?12:11.25f));
        assert(!boss.mRockHitState);
        boss.mJointPos[3].y=which==2?1:which==1?-2:0;
        step(2);dr2_fall(&a,&boss);
        assert(boss.mRockHitState==(which!=0));
        if(which)assert(a.mTimers[0]==50&&a.mRockPos.y==boss.mJointPos[3].y);
        damage(&boss);damage(&boss);assert(calls.damage==which&&calls.shocks==which&&calls.sounds==which);
        if(which)assert(boss.mRockHitState==2&&boss.mAction==2&&boss.mGohmaState==20);
    }
    boss.mRockHitState=0;boss.mJointPos[3].y=100;
    a.mRockState=DR2_ROCK_FALL;a.mRockPos.y=20;a.speed.y=-20;
    a.mpBtd=reinterpret_cast<fopAc_ac_c*>(uintptr_t(1));
    step(1);dragonStep(&a);assert(a.mRockPos.y==20);
    step(2);dr2_fall(&a,a.mpBtd);assert(!boss.mRockHitState&&a.mRockPos.y==0);
    a.mpBtd=&boss;a.mRockPos.y=20;a.speed.y=-20;
    step(1);dragonStep(&a);assert(a.mRockPos.y==100);
    ++boss.mBsPcId;step(2);dr2_fall(&a,&boss);
    assert(!boss.mRockHitState&&a.mRockPos.y==0&&calls.shocks==2);
    step(1);dragonStep(&a);liveBoss=nullptr;
    step(2);dr2_fall(&a,&boss);assert(!boss.mRockHitState&&calls.shocks==2);
    liveBoss=&boss;
}
void landingReader(){
    for(int order : {0,1,2,3}) {
        calls={};tags.clear();boss={};dr2_class a;
        rockSource=&a;reactions=0;
        a.mRockState=DR2_ROCK_FALL;a.mRockPos.y=20;a.speed.y=-20;
        boss.mJointPos[3].y=12;
        step(1);
        if(order==1)assert(!takeRock(&boss,true));
        dragonStep(&a);
        assert(a.mRockPos.y==12 && !calls.shocks && !calls.sounds);
        if(order!=1) {
            assert(takeRock(&boss,true));onRockPose(&boss);
            assert(boss.mRockHitState==2 && boss.mGohmaState==20 && reactions==1);
            assert(!takeRock(&boss,true) && a.mRockState==DR2_ROCK_FALL);
        }
        boss.mJointPos[3].y=-2;
        if(order==2) {step(1,2);dragonStep(&a);assert(!calls.shocks);}
        if(order==3) {step(2);++wwhd_fork_hit_stop_steps;}
        step(2);
        if(order==1)assert(takeRock(&boss,false));
        dr2_fall(&a,&boss);assert(!takeRock(&boss,false));
        assert(a.mRockPos.y==-2 && a.mTimers[0]==50 && a.mRockState==DR2_ROCK_RIDE_GOHMA);
        closeRockPose(&boss);
        assert(boss.mRockHitState==2 && boss.mGohmaState==21 && reactions==1);
        damage(&boss);assert(calls.damage==1 && calls.sounds==1 && calls.shocks==1);
        cracks=crackParticles=stuns=0;stopped=false;
        step(2);closeRockPose(&boss);assert(!stuns && boss.mGohmaState==21);
        stopped=true;step(2);closeRockPose(&boss);
        assert(stuns==1 && boss.mGohmaState==22 && boss.mTimers[0]==100);
        for(int i=1;i<100;++i){
            step(1);onRockPose(&boss);assert(boss.mTimers[0]==101-i);
            step(2);--boss.mTimers[0];closeRockPose(&boss);
            assert(boss.mCrackStage==(i>=60) && reactions==1 && stuns==1 && calls.damage==1);
            assert(cracks==int(i>=60) && crackParticles==3*cracks);
        }
    }
    for(int reason=0;reason<7;++reason) {
        calls={};tags.clear();boss={};dr2_class a;rockSource=&a;
        a.mRockState=DR2_ROCK_FALL;a.mRockPos.y=20;a.speed.y=-20;
        boss.mJointPos[3].y=12;step(1);dragonStep(&a);
        switch(reason) {
        case 0: ++boss.mBsPcId;break;
        case 1: ++a.mBsPcId;break;
        case 2: a.mRockState=DR2_ROCK_ATTACHED;break;
        case 3: rockSource=nullptr;break;
        case 4: a.mRockPos.y+=1;break;
        case 5: step(2);step(1);break;
        case 6: boss.mAction=ACT_END;break;
        }
        assert(!takeRock(&boss,true) && !boss.mRockHitState && !calls.damage);
        dr2Fall.actor=0;
    }
    rockSource=nullptr;
}
void rope(){
    Player p;dr2_class d;himo2_dr=&d;peg.mBsPcId=d.mKuiId;
    for(int dist:{499,500,525,900}){
        himo2_class a;a.mState=2;a.mpTarget=&peg;a.mStateTimer=dist==900?11:40;
        peg.current.pos.z=dist-100;
        step(1);ropeStep(&a,&p);assert((a.mState==10)==(dist<500));
        const int firstPitch=pitch;
        step(2);ropeStep(&a,&p);
        assert((a.mState==10)==(dist!=525));
        if(dist>=500)assert(pitch==firstPitch&&a.current.pos.z==50);
    }
    assert(calls.caught==3);
    himo2_class a;a.mState=2;a.mpTarget=&peg;a.mStateTimer=40;peg.current.pos.z=400;
    cancel=true;step(1);ropeStep(&a,&p);cancel=false;step(2);ropeStep(&a,&p);
    assert(!a.mpTarget&&calls.caught==3);
    a={};a.mState=2;a.mpTarget=&peg;a.mStateTimer=11;
    step(1);ropeStep(&a,&p);d.mRockState=1;step(2);ropeStep(&a,&p);
    assert(!a.mpTarget&&calls.caught==3);
    d.mRockState=0;
    a={};a.mState=2;a.mpTarget=&peg;a.mStateTimer=11;
    step(1);ropeStep(&a,&p);++d.mKuiId;step(2);ropeStep(&a,&p);
    assert(!a.mpTarget&&calls.caught==3);
    --d.mKuiId;
    for(int k:{1,2}){
        a={};a.mDemoState=6;a.mDemoTimer=120;d.mRockFallTimer=77;
        for(int i:{1,2}){
            p.mResetFlg0=i==k?0x200:0;step(i);ropeStep(&a,&p);
            if(i==1)assert(a.mDemoState==6&&a.mDemoTimer==120);
        }
        assert(a.mDemoState==7&&a.mDemoTimer==10&&d.mRockFallTimer==77&&!calls.orders);
    }
    a.mDemoState=6;p.mResetFlg0=0;step(1);ropeStep(&a,&p);step(2);ropeStep(&a,&p);
    assert(calls.orders==1&&d.mRockFallTimer==90);
}
void drop(){
    for(int release:{1,2})for(int land:{1,2})for(bool dragonFirst:{false,true}){
        calls={};boss={};Player p;dr2_class d;himo2_dr=&d;
        d.mRockPos.y=5000;
        himo2_class a;a.mpTarget=&peg;a.mState=HIMO2_HANG;a.mDemoState=5;
        auto pair=[&](int f){
            for(int k:{1,2}){
                step(k);
                if(!f&&k==release)a.mParameters=4;
                p.mResetFlg0=(f==3&&k==land)?0x200:0;
                if(dragonFirst)dragonStep(&d);
                ropeStep(&a,&p);
                if(!dragonFirst)dragonStep(&d);
            }
        };
        pair(0);assert(a.mDemoTimer==120&&a.mDemoState==6&&!a.mpTarget&&!peg.health);
        pair(1);pair(2);assert(a.mDemoTimer==118&&calls.orders==3);
        pair(3);assert(a.mDemoTimer==10&&a.mDemoState==7&&calls.orders==3);
        const int remaining=dragonFirst?89:88;
        assert(d.mRockFallTimer==remaining);
        for(int i=1;i<remaining;++i){
            pair(3+i);
            assert(d.mRockFallTimer==remaining-i);
            assert(d.mRockState==(i==remaining-1?DR2_ROCK_FALL:DR2_ROCK_ATTACHED));
        }
        // One initial stone sound, one drop. Each shake consumes two draws
        // and sets a three-tick counter before the next draw.
        assert(calls.particles==1&&calls.sounds==2&&calls.rng==46);
    }
}
int main(){
    boards();floors();rock();landingReader();rope();drop();
    dr2_class a;
    a.mRockState=DR2_ROCK_RETURN;a.home.pos.y=500;a.mRockPos.y=400;
    a.mRockAngle.x=440;a.mTailState=DR2_TAIL_PULLED;a.mRockShakeOffsetY=-10;
    auto draws=calls.rng;
    step(1);dragonStep(&a);
    assert(a.current.pos.y==15 && a.mRockPos.y==410 && a.mRockAngle.x==312);
    a.current.pos.y+=2;
    step(2);rockFollow.resume(&a);
    assert(a.current.pos.y==2 && a.mRockPos.y==400 && a.mRockAngle.x==440);
    a.mRockReturnWait=1;
    step(1);dragonStep(&a);assert(a.current.pos.y==2 && a.mRockReturnWait==1);
    step(2);rockFollow.resume(&a);
    a.mRockState=DR2_ROCK_RIDE_GOHMA;boss.mJointPos[3].y=87;boss.current.angle.y=410;
    step(1);dragonStep(&a);assert(a.mRockPos.y==87 && a.mRockAngle.y==410);
    step(2);rockFollow.resume(&a);
    a.mRockState=DR2_ROCK_RISE;boss.mJointPos[8].y=620;
    step(1);dragonStep(&a);assert(a.mRockPos.y==450 && a.current.pos.y==52);
    ++a.mBsPcId;step(2);rockFollow.resume(&a);
    assert(a.current.pos.y==52 && calls.rng==draws);
    std::puts("HYBRID_CHECK Gohma boards, floor replacement, ceiling impact and tail handoff passed");
}
