// Actor code extracted by hybrid_boss_flower.ps1. No archive or runtime.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <utility>
#include <unordered_map>
#include "hybrid_checks.h"
using u32=unsigned; using s32=int; using s16=short; using f32=float; using BOOL=int;
using u8=unsigned char; using s8=signed char;
unsigned pass=1, count=2, stamp=20, tagged, tagStep;
bool closing, paused, held;
float dt=.5f;
extern "C" __attribute__((visibility("default"))) unsigned wwhd_fork_hybrid(){return pass;}
namespace t60 {
bool tick30(){return closing;}
unsigned steps(){return count;}
float dt(){return ::dt;}
}
unsigned t60_step_counter(){return stamp;}
bool t60_held(unsigned){return held;}
float t60_set_dt(float t){return std::exchange(dt,t);}
std::unordered_map<unsigned,unsigned> latches;
void wwhd_t60_latch_set(unsigned key,unsigned step){
    tagged=key;tagStep=step;latches[key]=step;
}
bool wwhd_t60_latch_pending(unsigned key,unsigned step){
    auto it=latches.find(key);
    if(it==latches.end()) return false;
    if(it->second==step) return true;
    latches.erase(it);
    return false;
}
namespace gabi {
template<class T> struct Local {
    T data{};
    T* get(){return &data;}
    T* operator->(){return get();}
    T& operator*(){return data;}
    operator T*(){return get();}
};
unsigned ea(const void* p){return unsigned(reinterpret_cast<uintptr_t>(p));}
float fmadds(float a,float b,float c){return std::fma(a,b,c);}
int ftoi(float v){return int(v);}
}
#include "d/actor/d_a_bmd_hybrid.h"
#include "d/actor/d_a_tower_hybrid.h"
struct cXyz {
    float x{},y{},z{};
    void copy(const cXyz& other){*this=other;}
};
struct fopAc_ac_c {
    unsigned mBsPcId=42;
    int name=0xa8;
    struct {cXyz pos,angle;} current,old;
    cXyz eyePos;
};
struct dBgW {bool live=true; int moves=0; bool ChkUsed(){return live;}};
struct Matrix {short yaw{},angle{};float x{},y{},z{};bool hidden{};} base,tmp;
struct Mesh {
    dBgW data;
    dBgW* get(){return &data;}
    operator dBgW*(){return get();}
    dBgW* operator->(){return get();}
};
struct Anim {float frame=19; float getFrame(){return frame;} bool isStop(){return false;}} anim;
struct bmd_class : fopAc_ac_c {
    int mMode=3,mDemoMode=0,mSubMode=4,mBgOffTimer=0,mFlowerState=3,mRideCaught=0;
    short mPetalAngle=-4000;
    int mTimers[1]{},mDamageTimer{},mCamTypeMode{},mVineCount{},mVineCutTimer{};
    float mColBlend{},mWindRadiusDelta{};
    float speedF=0,gravity=-3,mGroundY=0;
    cXyz speed;
    struct {short x{},y{},z{};} shape_angle;
    Anim* mpBodyMorf=&anim;
    Matrix mBodyBgMtx,mPetalBgMtx[5];
    Mesh pm_bgw[6];
};
// Substitute only the resting tilt for the full motion/terrain solve.
static auto restingTilt(bmd_class* a){
    struct Start {short pitch,roll;} start{a->shape_angle.x,a->shape_angle.z};
    a->shape_angle.x=fork60::flower::tilt(start.pitch);
    a->shape_angle.z=fork60::flower::tilt(start.roll);
    return start;
}
namespace bmd_t60 {bool cbSkip(){return dt!=1 && !closing;}}
bool dScnPly_isPause(){return paused;}
int fpcM_GetName(fopAc_ac_c* a){return a->name;}
float REG0_F(int){return 0;}
int REG0_S(int){return 0;}
void cLib_addCalc2(float* x,float target,float rate,float limit){
    assert(dt==1);
    *x+=std::clamp((target-*x)*rate,-limit,limit);
}
namespace mDoMtx_stack_c {Matrix* get(){return &base;}}
Matrix* calc_mtx(){return &tmp;}
void PSMTXCopy(Matrix* a,Matrix* b){*b=*a;}
void MtxScale(float,float,float,bool){tmp.hidden=true;}
void cMtx_YrotM(Matrix* m,short v){m->yaw=v;}
void cMtx_ZrotM(Matrix* m,short v){m->angle=v;}
void MtxTrans(float x,float y,float z,bool){
    const double a=tmp.angle*(3.141592653589793/32768.);
    tmp.x+=float(x*cos(a)-y*sin(a)); tmp.y+=float(x*sin(a)+y*cos(a)); tmp.z+=z;
}
void dBgW_Move(dBgW* bg){++bg->moves;}
struct Sphere {
    struct {cXyz mVec;} mGObjAt;
    struct {cXyz mCenter;} mSph;
    int mAtType=0x400000; float radius=600;
    void SetC(cXyz* p){mSph.mCenter=*p;}
    void SetR(float r){radius=r;}
};
struct bst_class {
    unsigned mBsPcId=93;
    int mBeamState[10]{}; cXyz mBeamPos[10],mBeamSpeed[10],mBeamAngle[10]; Sphere mCcD_beams[10];
    float mBeamLength[10]{};
    struct {int v=0;} mpBeamModel[10];
    struct {int roomNo=0;} current;
};
bst_class* activeHead;
bst_class* bstBaseActor(u32 a){assert(a==gabi::ea(activeHead));return activeHead;}
template<class T> T* bstBaseAddress(u32 a){
    auto off=a-gabi::ea(activeHead);assert(off+sizeof(T)<=sizeof(*activeHead));
    return reinterpret_cast<T*>(reinterpret_cast<char*>(activeHead)+off);
}
struct dBgS_PolyPassChk {int __vtbl;};
struct dBgS_GrpPassChk {int __vtbl;};
struct cBgS_PolyInfo {int __vtbl;};
struct BstBaseGround : dBgS_PolyPassChk,dBgS_GrpPassChk,cBgS_PolyInfo {cXyz m_pos;};
struct BstBaseLine : dBgS_PolyPassChk,dBgS_GrpPassChk,cBgS_PolyInfo {cXyz start,end;struct {cXyz mEnd;} mLin;};
struct dComIfG_inf_c {struct {int mBgS,mCcS,mVibration;} play;} world;
struct BstBaseVtable {enum {LinePoly,Group,LineInfo,GroundPoly,GroundInfo};};
int BstBaseLineVtable, registrations, liveLines;
float wall=1000,groundHeight=0;
struct Constants {float mTwoThousand=2000,mFiveHundred=500,mFifty=50,mZero=0,mOne=1,mHalf=.5f,mFive=5;};
Constants bstMoveConstants(){return {};}
void* BstBase_dComIfGp_get(){return &world;}
float BstBase_dBgS_GroundCross(int*,BstBaseGround*){return groundHeight;}
void dBgS_LinChk_ct(BstBaseLine*,int,bool){++liveLines;}
void BstBase_lineSet(BstBaseLine* l,cXyz* a,cXyz* b,void*){l->start=*a;l->end=*b;}
bool BstBase_dBgS_LineCross(int*,BstBaseLine* l){
    assert(l->start.y==150 && l->end.y==150);
    if (l->start.x>wall || wall>l->end.x) return false;
    l->mLin.mEnd={wall,l->start.y,0};
    return true;
}
void BstBase_lineDtor(BstBaseLine*,int){--liveLines;}
void BstBase_sphereMove(Sphere* s,cXyz* p){
    s->mGObjAt.mVec.x=p->x-s->mSph.mCenter.x;
    s->SetC(p);
}
void BstBase_collisionSet(int*,Sphere* s){
    assert(tagged==gabi::ea(s)+5 && tagStep==stamp);
    ++registrations;
}
int BstBaseGroundVtable,bursts,shocks,booms;
constexpr int JA_SE_CM_BST_BEAM_BOMB=1;
void dBgS_GndChk_ct(BstBaseGround*,int,bool){}
void BstBase_groundDtor(BstBaseGround*,int){}
void BstBase_sphereStart(Sphere* s,cXyz* p){s->SetC(p);}
void BstBase_PSVECAdd(cXyz* a,cXyz* b,cXyz* c){*c={a->x+b->x,a->y+b->y,a->z+b->z};}
void BstBase_cXyz_subtract(cXyz* a,cXyz* out,cXyz* b){*out={a->x-b->x,a->y-b->y,a->z-b->z};}
Matrix& bstBaseModelMatrix(){return tmp;}
void BstBase_matrixTranslate(...){}
void BstBase_mDoMtx_YrotM(...){}
void BstBase_mDoMtx_XrotM(...){}
void BstBase_mDoMtx_stack_scaleM(...){}
void mtx_copy(...){}
struct Model {Matrix mBaseTransformMtx;} model;
Model* bstMoveModel(unsigned){return &model;}
struct Tuning {int mRegS[3]{};float mRegF[6]{};};
Tuning bstMoveTuning(){return {};}
void BstBase_cLib_addCalc(float* f,float,float,float step){*f+=step;}
void beam_eff_set(...){++bursts;}
void BstBase_shock(...){++shocks;}
int BstBase_reverb(int){return 0;}
void BstBase_mDoAud_seStart(...){++booms;}
using dCcD_Sph=Sphere;
struct bdk_class : fopAc_ac_c {
    cXyz m25DC,m25E8,m25F4,mWindPos[10],mWindSpeed[10];
    int mWindAge[10]{},mTowerBattle=1;
    float m2608=0;
    Sphere mWindAtSph[10];
};
struct {int mInitialized;} non_pos_guard;
cXyz non_pos;
float REG8_F(int){return 0;}
float fadds_ppc(float a,float b){return a+b;}
void cMtx_YrotS(Matrix*,float){}
void MtxPosition(cXyz* p,cXyz* q){*q=*p;}
void cLib_addCalc0(float*,float,float){}
void PSVECAdd(cXyz* a,cXyz* b,cXyz* c){*c={a->x+b->x,a->y+b->y,a->z+b->z};}
void dCcD_Sph_StartCAt(Sphere* s,cXyz* p){s->SetC(p);s->mGObjAt.mVec={};}
void dCcD_Sph_MoveCAt(Sphere* s,cXyz* p){BstBase_sphereMove(s,p);}
void dComIfG_Ccsp_Set(Sphere*){++registrations;}
#include "boss.inc"

int sounds,particles;
enum {JA_SE_CM_BKM_FLW_WAVING,JA_SE_CM_BKM_BODY_CLOSE,JA_BGM_PAST_BKM,JA_BGM_KINDAN_BOSS,
      dRes_INDEX_BMD_BCK_HANA_TOJIRU_e,JA_SE_CV_BKM_CUT_VINE_1,JA_SE_CM_BKM_CUT_VINE,
      ID_AK_JN_SIBOUBAKUEN,ID_AK_JN_SIBOUFLASH,Bmdhand_Cut=10};
namespace J3DFrameCtrl {enum {EMode_NONE};}
namespace dPa_name {enum {ID_AK_SN_BKMCLOSEHOUSHI00};}
namespace mDoAudioApi {void bgmStart(int){}}
void fopAcM_seStart(...){++sounds;}
void fopAcM_monsSeStart(...){++sounds;}
void mDoAud_seStart(...){++sounds;}
int dComIfGp_getReverb(int){return 0;}
int fopAcM_GetRoomNo(...){return 0;}
void dComIfGp_particle_set(...){++particles;}
int bmd_startStageName0(){return 0;}
int frame_s16(Anim* a){return int(a->frame);}
void anm_init(...){anim.frame=0;}
void cLib_addCalcAngleS2(short* v,int target,int scale,int maxStep){
    *v+=std::clamp((target-*v)/scale,-maxStep,maxStep);
}
void closeFlower(bmd_class* i_this){
    fopAc_ac_c* actor=i_this;
    [[maybe_unused]] bool bVar1=false;
    switch(i_this->mSubMode){
#include "closing.inc"
    }
}
struct Hand : fopAc_ac_c {
    int mHandStep=1,mAction=0,mTimers[1]{},mCcOffTimer=0;
    float mDriftY{},mDriftZ{},mSwayAmp{};
    struct Hit {bool hit; bool ChkTgHit(){return hit;}} mEyeSph{},mChainSph{};
};
struct {int mRegrowTime=90;} l_HIO;
float cM_rndF(float){return 10;}
void cut(Hand* i_this,bmd_class* boss){
    fopAc_ac_c* actor=i_this;
    gabi::Local<cXyz> local_58;
    struct Pending { bool cut; }; auto handInterval=[](auto*){ return Pending{}; };
#include "cut.inc"
}
static void windows(){
    dt=1;pass=1;closing=true;
    bmd_class a; a.mSubMode=3;a.mFlowerState=1;a.mPetalAngle=0;
    a.mTimers[0]=100;
    for(int i=0;i<100;++i){
        assert(fork60::flower::supported(&a) && a.mSubMode==3);
        --a.mTimers[0];closeFlower(&a);
    }
    assert(a.mSubMode==4 && sounds==1);
    for(int i=0;i<28;++i){
        anim.frame=float(i);
        int before=a.mPetalAngle;
        auto mid=flowerHalf(&a);
        closeFlower(&a);
        assert(mid==before+(a.mPetalAngle-before)/2);
        assert(a.mFlowerState==(i<20?2:3));
        assert(a.mDamageTimer==(i<23?0:200));
    }
    assert(sounds==2 && particles==1);
    a.mRideCaught=5;anim.frame=28;closeFlower(&a);
    assert(a.mMode==5 && a.mRideCaught==4);
    Hand h; a.mVineCount=1; h.mEyeSph.hit=h.mChainSph.hit=true;
    h.mHandStep=0;cut(&h,&a);assert(a.mVineCount==1);
    h.mHandStep=1;cut(&h,&a);
    assert(h.mAction==Bmdhand_Cut && a.mVineCount==0 && a.mVineCutTimer==3);
    assert(h.mTimers[0]==90 && h.mCcOffTimer==20 && particles==3);
}
static void gust(){
    bdk_class a;
    a.mWindAge[0]=25;a.mWindPos[0].x=20;a.mWindSpeed[0].x=100;
    a.mWindAge[1]=1;a.mWindAge[2]=3;a.mWindAtSph[2].mAtType=0x200000;
    closing=false;pass=1;dt=.5f;registrations=0;++stamp;
    kankyo_cont(&a);
    auto& s=a.mWindAtSph[0];
    assert(registrations==2 && s.mSph.mCenter.x==70 && a.mWindPos[0].x==70 && a.mWindAge[0]==25);
    assert(s.mGObjAt.mVec.x==100 && tagged==gabi::ea(&s)+5 && tagStep==stamp);
    closing=true;dt=1;++stamp;kankyo_cont(&a);
    assert(s.mSph.mCenter.x==120 && a.mWindAge[0]==0 && a.mWindAge[1]==2);
    assert(s.mGObjAt.mVec.x==100 && tagStep==stamp && registrations==12);
}

static void flower(){
    bmd_class a;
    using namespace fork60::flower;
    assert(supported(&a));
    a.shape_angle.x=15; a.shape_angle.z=-15;
    assert(tilt(15)==15 && tilt(-15)==-15 && tilt(512)==496 && tilt(-512)==-496);
    for(int tick=0;tick<102;++tick) {
        a.current.pos.y+=a.speed.y;
        a.speed.y+=a.gravity;
        if(a.current.pos.y<a.mGroundY){a.current.pos.y=a.mGroundY;a.speed.y=0;}
        assert(supported(&a));
    }
    a.speed.y=1; assert(!supported(&a)); a.speed.y=0;
    a.pm_bgw[3]->live=false; assert(!supported(&a)); a.pm_bgw[3]->live=true;
    a.mBgOffTimer=1; assert(!supported(&a)); a.mBgOffTimer=0;
    a.mDemoMode=100; assert(!supported(&a)); a.mDemoMode=0;
    a.mFlowerState=2;
    assert(flowerHalf(&a)==-4100);
    anim.frame=20;
    assert(flowerHalf(&a)==-4328);
    flowerBackground(&a,flowerHalf(&a));
    for (auto& bg:a.pm_bgw) assert(bg->moves==1);
    for (auto& m:a.mPetalBgMtx) {
        const double angle=-4328*3.141592653589793/32768.;
        assert(m.angle==-4328 && !m.hidden);
        assert(m.y==float(200*sin(angle)+15*cos(angle)));
    }
    assert(a.mPetalAngle==-4000 && a.mBodyBgMtx.angle==0);
    assert(hinge(-16380,656)==-16382);
    a.mFlowerState=3;
    fopAc_ac_c p; p.mBsPcId=12; p.current.pos.x=500;p.current.pos.z=-100;
    auto ride=[&]{ride_call_back(a.pm_bgw[1],&a,&p);};
    dBgW wrong;
    ride_call_back(&wrong,&a,&p);
    pass=2;ride();pass=0;ride();pass=1;
    paused=true;ride();paused=false;held=true;ride();held=false;
    assert(!a.mRideCaught && p.current.pos.x==500);
    flowerPhysical(&a);
    ride();ride_call_back(a.pm_bgw[5],&a,&p);
    assert(a.mRideCaught==5 && p.current.pos.x==300 && p.old.pos.x==300 && dt==.5f);
    assert(p.current.pos.z==-50 && p.old.pos.z==-50);
    ++stamp;closing=true;finishFlower(&a);
    assert(a.mPetalAngle==-4328);
    ride();assert(p.current.pos.x==100 && p.current.pos.z==0);
    ++stamp;closing=false;a.mRideCaught=0;p.current.pos.x=500;ride();
    ++stamp;closing=true; // exited before close
    assert(a.mRideCaught==5 && p.current.pos.x==300);
    ++stamp;closing=false;ride();
    ++stamp;closing=true;p.mBsPcId=13;p.current.pos.x=500;ride();
    assert(p.current.pos.x==100);
    a.mFlowerState=0;closing=false;++stamp;ride();
    assert(a.mBgOffTimer==20);
    a.mBgOffTimer=0;a.mFlowerState=3;
    pass=0;closing=false;p.current.pos.x=500;ride();assert(p.current.pos.x==500);
    closing=true;ride();assert(p.current.pos.x==100);
}
// fapGm_Execute finishes the clock before advancing the raw counter.
static void nextStep(){
    fork60::hit_clock::finishStep(false);
    ++stamp;
    closing=!closing;
}
static void freezePair(bool menu){
    const unsigned before=fork60::hit_clock::stamp();
    for(int i=0;i<2;++i){
        if(menu) fork60::hit_clock::noteActorPause();
        fork60::hit_clock::finishStep(!menu);
        ++stamp;
        closing=!closing;
    }
    assert(fork60::hit_clock::stamp()==before);
}
static void pauseCases(){
    pass=1;dt=.5f;anim.frame=21;
    for(bool menu:{false,true}) for(bool riderFirst:{false,true}){
        bmd_class a;
        fopAc_ac_c p; p.mBsPcId=12;p.current.pos={500,0,-100};
        ++stamp;closing=false;
        // A catch before the hinge update stops it at its starting angle.
        a.shape_angle={512,0,-512};
        if(!riderFirst) flowerPhysical(&a);
        ride_call_back(a.pm_bgw[1],&a,&p);
        if(riderFirst) flowerPhysical(&a);
        const int stop=riderFirst?-4000:-4328;
        const int tilt=riderFirst?512:496;
        assert(a.mPetalBgMtx[1].angle==stop && a.mPetalAngle==-4000);
        assert(a.shape_angle.x==tilt && a.shape_angle.z==-tilt);
        assert(a.mRideCaught==5 && p.current.pos.x==300 && p.current.pos.z==-50);
        nextStep();freezePair(menu);
        // The closing motion solve has restored the starting tilt.
        a.shape_angle={512,0,-512};
        if(riderFirst) ride_call_back(a.pm_bgw[2],&a,&p);
        finishFlower(&a);
        closeFlower(&a);
        assert(a.mRideCaught==4);
        if(!riderFirst) ride_call_back(a.pm_bgw[2],&a,&p);
        ride_call_back(a.pm_bgw[4],&a,&p);
        hybridCheck("flower-pull",p.current.pos.x==100 && p.old.pos.x==100 &&
                    p.current.pos.z==0 && p.old.pos.z==0 && dt==.5f,
                    "menu=%d first=%d x=%g z=%g",menu,riderFirst,p.current.pos.x,p.current.pos.z);
        hybridCheck("flower-stroke",a.mPetalAngle==stop && a.shape_angle.x==tilt &&
                    a.shape_angle.z==-tilt && a.mMode==5 && a.mSubMode==0 &&
                    a.mRideCaught==(riderFirst?4:5),
                    "menu=%d first=%d angle=%d mode=%d",menu,riderFirst,a.mPetalAngle,a.mMode);
    }
}
static void interruptions(){
    enum Change { Gap, Boss, Rider, Cancel, ReplaceAngle, Leave, Unsplit };
    for(auto change:{Gap,Boss,Rider,Cancel,ReplaceAngle,Leave,Unsplit}){
        bmd_class a;
        fopAc_ac_c p; p.mBsPcId=12;p.current.pos.x=500;
        nextStep();assert(!closing);
        flowerPhysical(&a);
        ride_call_back(a.pm_bgw[0],&a,&p);
        nextStep();freezePair(true);
        switch(change){
        case Gap: nextStep();nextStep();break; // two missed live updates
        case Boss: ++a.mBsPcId;break;
        case Rider: ++p.mBsPcId;break;
        case Cancel: a.mRideCaught=0;break;
        case ReplaceAngle: a.mPetalAngle=-6000;break;
        case Leave: a.mSubMode=5;break;
        case Unsplit: break;
        }
        finishFlower(&a,change!=Unsplit);
        // Only a rider replacement leaves the original boss catch intact.
        const int expected=change==Rider?-4328:change==ReplaceAngle?-6000:-4000;
        hybridCheck("flower-interrupt",a.mPetalAngle==expected,
                    "change=%d angle=%d expected=%d",int(change),a.mPetalAngle,expected);
        if(change==Gap || change==Boss || change==Rider || change==Cancel){
            p.current.pos.x=500;
            ride_call_back(a.pm_bgw[3],&a,&p);
            hybridCheck("flower-interrupt",p.current.pos.x==100 && a.mRideCaught==5,
                        "fresh ride change=%d x=%g",int(change),p.current.pos.x);
        }
        a.mSubMode=4;a.mRideCaught=5;a.mPetalAngle=-4000;
        finishFlower(&a);
        assert(a.mPetalAngle==-4000); // consumed or discarded, never replayed
    }
}
static void background(){
    for(bool atClose:{false,true}) for(bool riderFirst:{false,true}){
        ++stamp;closing=atClose;
        bmd_class a;a.mFlowerState=0;a.mMode=0;a.mSubMode=1;
        fopAc_ac_c p;
        auto ride=[&]{ride_call_back(a.pm_bgw[5],&a,&p);};
        auto execute=[&]{
            if(closing){finishFlower(&a);flowerBackground(&a,a.mPetalAngle);}
            else flowerPhysical(&a);
        };
        if(riderFirst) ride();
        execute();
        if(!riderFirst) ride();
        assert(a.mBgOffTimer==20);
        for(int elapsed=1;elapsed<=41;++elapsed){
            nextStep();
            if(elapsed==1 || elapsed==40) freezePair(riderFirst);
            if(elapsed==19) freezePair(!riderFirst);
            if(elapsed==5 || elapsed==6) ride(); // hidden mesh cannot refresh a hide
            execute();
            const int remaining=20-elapsed/2;
            bool correct=a.mBodyBgMtx.hidden==(remaining!=0);
            for(auto& m:a.mPetalBgMtx) correct &= m.hidden==(remaining!=0);
            hybridCheck("flower-bg",a.mBgOffTimer==remaining && correct,
                        "close=%d first=%d elapsed=%d timer=%d hidden=%d",
                        atClose,riderFirst,elapsed,a.mBgOffTimer,a.mBodyBgMtx.hidden);
        }
        ride();assert(a.mBgOffTimer==20);
    }
    for(int replacement:{0,20,30,100,30000}){
        bmd_class a;a.mFlowerState=0;
        fopAc_ac_c p;
        ++stamp;closing=false;
        ride_call_back(a.pm_bgw[5],&a,&p);
        nextStep();freezePair(true);
        if(replacement==20) ++a.mBsPcId; // same guest address, new boss
        a.mBgOffTimer=replacement;
        finishFlower(&a);
        const int native=std::max(0,replacement-1);
        hybridCheck("flower-bg-replace",a.mBgOffTimer==native,
                    "replacement=%d timer=%d",replacement,a.mBgOffTimer);
        nextStep();flowerPhysical(&a);assert(a.mBgOffTimer==native);
    }
    // Clear at close and board again after that execute, before the next midpoint.
    {
        bmd_class a;a.mFlowerState=0;
        fopAc_ac_c p;
        ++stamp;closing=false;
        ride_call_back(a.pm_bgw[1],&a,&p);
        nextStep();finishFlower(&a);
        a.mBgOffTimer=0;
        ride_call_back(a.pm_bgw[3],&a,&p);
        nextStep();flowerPhysical(&a);
        hybridCheck("flower-bg-replace",a.mBgOffTimer==20,"late re-entry timer=%d",a.mBgOffTimer);
        nextStep();finishFlower(&a);assert(a.mBgOffTimer==19);
    }
    // Interrupt after the first close has actually armed midpoint counting.
    for(int replacement:{0,20,30,100,30000}){
        bmd_class a;a.mFlowerState=0;
        fopAc_ac_c p;
        ++stamp;closing=false;
        ride_call_back(a.pm_bgw[5],&a,&p);
        nextStep();finishFlower(&a);assert(a.mBgOffTimer==20);
        a.mBgOffTimer=0;
        nextStep();
        if(replacement==20) ride_call_back(a.pm_bgw[2],&a,&p); // clear and re-enter
        else a.mBgOffTimer=replacement;
        flowerPhysical(&a);
        hybridCheck("flower-bg-replace",a.mBgOffTimer==replacement,
                    "midpoint replacement=%d timer=%d",replacement,a.mBgOffTimer);
        nextStep();finishFlower(&a);
        const int due=replacement==20?20:std::max(0,replacement-1);
        hybridCheck("flower-bg-replace",a.mBgOffTimer==due,
                    "close replacement=%d timer=%d",replacement,a.mBgOffTimer);
        nextStep();flowerPhysical(&a);
        assert(a.mBgOffTimer==due-(replacement==20));
    }
}
static void beam(){
    pass=1;closing=false;assert(fork60::boss::middle());
    bst_class a;
    a.mBeamPos[0]={0,100,0};a.mBeamSpeed[0]={160,-20,0};
    activeHead=&a;
    a.mBeamState[0]=1;beam_move(&a);
    assert(!registrations && !liveLines);
    a.mBeamState[0]=2;
    beam_move(&a);
    auto& s=a.mCcD_beams[0];
    assert(registrations==1 && !liveLines && tagStep==stamp && tagged==gabi::ea(&s)+5);
    assert(s.mSph.mCenter.x==80 && s.mSph.mCenter.y==90 && s.mGObjAt.mVec.x==160 && s.mGObjAt.mVec.y==-20);
    assert(a.mBeamPos[0].x==80 && a.mBeamState[0]==2);
    closing=true;assert(!fork60::boss::middle());
    ++stamp;beam_move(&a);
    assert(s.mSph.mCenter.x==160 && s.mGObjAt.mVec.x==160 && a.mBeamLength[0]==.5f);
    assert(!bursts && !shocks && !booms && registrations==2);
    groundHeight=75;closing=false;++stamp;beam_move(&a);
    assert(registrations==3 && a.mBeamState[0]==0 && bursts==1);
    closing=true;++stamp;beam_move(&a);beam_move(&a);
    assert(a.mBeamState[0]==0 && bursts==1 && shocks==1 && booms==1 && registrations==3);
    ++stamp;a.mBeamState[0]=1;beam_move(&a);
    assert(tagStep==stamp && registrations==4);
    for(float stop:{79.f,81.f}){
        closing=false;++stamp;wall=stop;groundHeight=0;
        a.mBeamState[0]=2;a.mBeamPos[0]={0,100,0};
        const int n=bursts;
        beam_move(&a);
        assert(bursts==n+(wall<=80));
        closing=true;++stamp;beam_move(&a);
        assert(s.mGObjAt.mVec.x==stop && a.mBeamPos[0].x==stop);
        assert(!liveLines && bursts==n+1 && booms==bursts && shocks==bursts);
    }
    closing=false;pass=0;assert(!fork60::boss::middle());
    pass=2;assert(!fork60::boss::middle());
}
int main(){
    flower();pauseCases();interruptions();background();beam();windows();gust();
    if(hybridResults()) return 1;
    std::puts("hybrid_boss_flower passed");
}
extern "C" { unsigned wwhd_fork_hit_stop_steps=0; }
