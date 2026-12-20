// FORK: see hybrid_surfaces.ps1. Actual actor functions, host math and
// instrumented engine services. No guest memory, assets or game binary.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <utility>
#include "hybrid_reference.h"
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"%d: %s\n",__LINE__,#x); std::exit(1); } } while (0)
using f32=float; using u32=unsigned; using s32=int; using s16=short;
using s8=signed char; using u8=unsigned char; using BOOL=int;
constexpr int TRUE=1;
template<class T> using be=T;
struct cXyz {
    float x=0,y=0,z=0;
    void set(float a,float b,float c) { *this={a,b,c}; }
    void copy(const cXyz& p) { *this=p; }
    cXyz operator-(cXyz p) const {return {x-p.x,y-p.y,z-p.z};}
    cXyz outprod(cXyz p) const {return {y*p.z-z*p.y,z*p.x-x*p.z,x*p.y-y*p.x};}
};
struct Place { cXyz pos,angle; int roomNo=0; };
struct Actor { unsigned mBsPcId=11; Place current,home; int mProcName=0; u32 parentActorID=11; } player;
static unsigned stamp=0;
u32 t60_step_counter() { return stamp; }
Actor* dComIfGp_getPlayer(int) { return &player; }
Actor* dComIfGp_getLinkPlayer() { return &player; }
float dt=.5f;
unsigned mode=1, steps=2, mark=11;
bool tick=false,held=false;
int swaps=0,sounds=0,bits=0;
#define GABI_GAME_BUILD 1
#define GABI_T60 1
#include "d/fork_hybrid.h"
#include "d/fork_passengers.h"
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
static unsigned passengers;
extern "C" unsigned wwhd_fork_passengers(unsigned, unsigned) { return passengers; }
bool t60_held(unsigned) { return held; }
float t60_set_dt(float f) { return std::exchange(dt,f); }
void t60py_swap_begin() { ++swaps; }
void t60py_swap_end() { --swaps; }
void wwhd_t60_latch_set(unsigned, unsigned m) { mark=m; }
namespace t60wc { unsigned keyWhole(unsigned a) { return a|1; } }
namespace t60 {
float dt() { return ::dt; }
bool tick30() { return tick; }
unsigned steps() { return ::steps; }
}
namespace t60objw {
template<class T> struct Logic { static constexpr int kOps=0; };
bool cbSkip() { return dt!=1 && !tick; }
}
namespace t60w {
template<class T> struct Guard {
    float prev=dt;
    bool skip=dt!=1 && !tick, model=false;
    Guard(T* a,int) { if(dt!=1) mark=a->mBsPcId; dt=1; }
    ~Guard() { dt=prev; }
};
}
template<class T> struct ProtectedLocal {
    T value{};
    T* get() { return &value; }
    T* operator->() { return get(); }
    T& operator*() { return value; }
    operator T*() { return get(); }
};
struct dSv_info_c {
    struct { struct { void onEventBit(int) { ++bits; } } mEvent; } mSavedata;
} saveData;
namespace gabi {
template<class T> using Local=ProtectedLocal<T>;
unsigned ea(Actor*) { return 100; }
template<class T> T* at(unsigned) { return &saveData; }
uintptr_t ea(cXyz* a) { return reinterpret_cast<uintptr_t>(a); }
template<class T> T* at(uintptr_t a) { return reinterpret_cast<T*>(a); }
int ftoi(float f) { return int(f); }
float fmadds(float a,float b,float c) { return std::fma(a,b,c); }
float fnmsubs(float a,float b,float c) { return std::fma(-a,b,c); }
float fmsubs(float a,float b,float c) { return std::fma(a,b,-c); }
}
#include "d/actor/fork_surface.h"

float cM_ssin(s16 a) { return std::sin(a*3.14159265f/32768); }
// Stack double for zero yaw. Keep Z rotation in short-angle units so
// counterrotation and wraparound are observable separately from translation.
struct Basis { float x,y,z,roll,unused[8]; };
namespace mDoMtx_stack_c {
Basis stack;
Basis* get() { return &stack; }
void transS(float x,float y,float z) { stack={x,y,z,0,{}}; }
void YrotM(s16 y) { CHECK(!y); }
void ZrotM(s16 angle) { stack.roll=s16(int(stack.roll)+angle); }
void transM(float x,float y,float z) {
    float s=cM_ssin(stack.roll), c=cM_ssin(stack.roll+16384);
    stack.x+=x*c-y*s; stack.y+=x*s+y*c; stack.z+=z;
}
}
void PSVECAdd(cXyz* a,cXyz* b,cXyz* c) { *c={a->x+b->x,a->y+b->y,a->z+b->z}; }
void MTXCopy(Basis* a,Basis* b) { *b=*a; }
cXyz gondolaOffsets[6];
unsigned offsetsInitialized;
struct J3DModel { Basis mBaseTransformMtx{}; int calls=0; void calc() { ++calls; } };
struct dBgW {
    bool used=true;
    u32 m_id=2;
    int moves=0;
    float base=0,old=0,now=0;
    bool ChkUsed() { return used; }
    Basis* pose=nullptr;
    void Move() { ++moves; old=now; now=pose ? pose->x:base; }
};
unsigned dComIfGs_ea() { return 0; }
int param(Actor*,int,int) { return 0; }
bool ferrisIsSwitch(dSv_info_c*,int,int) { return true; }
void ferrisOffSwitch(dSv_info_c*,int,int) {}
cXyz* dKyw_get_wind_vec() { return &player.current.pos; }
int ferrisAtan2s(float,float) { return -32768; }
void ferrisSound(int) { ++sounds; }
void ferrisSoundVolume(int,cXyz*,unsigned) { ++sounds; }
struct cCcS {} collisionServer;
cCcS* dComIfG_Ccsp() { return &collisionServer; }
struct dCcD_Sph {
    cXyz center;
    float radius=0;
    int registrations=0;
    void SetC(cXyz* p) { center=*p; }
    void SetR(float r) { radius=r; }
};
struct dCcD_Cyl : dCcD_Sph {
    float height=0;
    void SetH(float h) { height=h; }
};
void ferrisRegisterCollision(cCcS* server,dCcD_Sph* shape) {
    CHECK(server==&collisionServer);
    ++shape->registrations;
}
using Vec3f=cXyz;
cXyz collisionOrigin,sphereOrigin;
unsigned collisionOriginInitialized,sphereOriginInitialized;
void PSMTXMultVec(Basis* m,cXyz* v,cXyz* out) {
    const float s=cM_ssin(m->roll), c=cM_ssin(m->roll+16384);
    out->set(m->x+v->x*c-v->y*s,m->y+v->x*s+v->y*c,m->z+v->z);
}
struct Act_c : Actor {
    enum { PRM_SWSAVE_W=8, PRM_SWSAVE_S=0 };
    dBgW bg[6], *mpBgW[6];
    int mRideState[6]{}, events=0;
    s16 mRideWaveAngle[5]{};
    dCcD_Cyl mGondolaCyl[5],mGondolaCyl2[5];
    dCcD_Sph mHangSph[5];
    s16 mRotAngle=32760,mRotSpeed=43,mRotState=1,mRotTimer=0,mEventState=0;
    s16 mFrameTimer=0,mGondolaWaveTimer=32700,mGondolaWaveAngle=0;
    s16 mEventIdx_kanban_start=1,mEventIdx_kanban_vive=2;
    float leanBase=0;
    Basis mMtx[6]{};
    J3DModel models[6],*mpModel[6];
    cXyz shape_angle,mRidePos;
    Act_c() {
        for(int i=0;i<6;i++) {
            mpBgW[i]=&bg[i]; bg[i].pose=&mMtx[i]; mpModel[i]=&models[i];
        }
    }
    void set_mtx(s32);
    void make_lean() { leanBase=mMtx[3].x; }
    bool now_event(int) { return false; }
    bool set_event(int) { return true; }
    void exe_event() { ++events; }
    void set_collision();
    void angle_mng();
    void rot_mng();
    BOOL _execute();
};
#include "wave.inc"
using fopAc_ac_c=Actor;
#include "ride.inc"
#include "matrices.inc"
#define Mtx34 Basis
#include "shapes.inc"
#undef Mtx34
#include "rotation.inc"
#include "wheel.inc"

#define T60_SMOOTH(...) CHECK(dt==1)
#define T60_SMOOTH2(...) CHECK(dt==1)
constexpr float zeroValueHD=0;
float fadds_ppc(float a,float b) { return a+b; }
float fsubs_ppc(float a,float b) { return a-b; }
float fmuls_ppc(float a,float b) { return a*b; }
#include "chase.inc"
#include "ease.inc"
#define addCalc cLib_addCalc
struct LeafColor {};
struct Quaternion {float x=0,y=0,z=0,w=1;};
struct LeafEmitter { int plays=0; void playCreateParticle() { ++plays; } };
int dComIfGp_getReverb(int) { return 0; }
void seStartLevel(int,cXyz*,int,int) { ++sounds; }
void getParticleColors(LeafColor*,LeafColor*) {}
void colorEmitter(LeafEmitter**,LeafColor*) {}
void cCcS_Set(cCcS*,void*) {}
void mDoMtx_quatSlerp(Quaternion*,Quaternion*,Quaternion*,float) {}
void copyRotation(Quaternion*,Quaternion*) {}
float fopAcM_searchActorDistanceXZ(Actor* a,Actor* b) {
    return std::hypot(a->current.pos.x-b->current.pos.x,a->current.pos.z-b->current.pos.z);
}
void resetRotation(Actor*) {}
struct daLlift_c : Actor {
    J3DModel model,*mpModel=&model;
    dBgW bg,*mpBgW=&bg;
    LeafEmitter e,*mEmitter1=nullptr,*mEmitter3=&e,*mEmitter4=nullptr;
    Quaternion mCurrentRotation,mTargetRotation;
    cXyz eyePos;
    struct { void SetC(cXyz*) {} } mCyl;
    s16 mActorLifetimeFrameCount=0,mTiltAngle=0;
    u8 mStartDelay=0,mbPlayerRiding=0,mbRiseWobble=0,mbDescendReady=1,mbIsDescending=1,mbIsAscending=0;
    int effects=0;
    float visual=0;
    void set_mtx() { visual=current.pos.y; }
    void setMoveBGMtx() { bg.base=current.pos.y; }
    void emitterCtrl() { ++effects; }
    s32 MoveDownLift();
    s32 _execute();
};
#include "descent.inc"
#include "leaf.inc"
namespace leafTest {
using u16=uint16_t;
static int rolls,tilts;
static cXyz up_vec{0,1,0};
int fopAcM_GetName(Actor* a){return a->mProcName;}
float cM_rndFX(float){++rolls;return 0;}
float cM_scos(s16 a){return cM_ssin(s16(a+16384));}
float PSVECSquareMag(cXyz* a){return a->x*a->x+a->y*a->y+a->z*a->z;}
float sqrtf_guest(float x){return std::sqrt(x);}
bool normalizeRS(cXyz* a){return PSVECSquareMag(a)>0;}
void cLib_addCalcAngleS2(s16*,s16,int,int){CHECK(dt==1);++tilts;}
namespace mDoMtx_stack_c {
void YrotS(s16 y){CHECK(!y);}
void multVec(cXyz* v,cXyz* out){*out=*v;}
}
#include "leafRide.inc"
void run(){
    Actor& link=player;
    Actor crate;
    const auto saved=player;
    link.mProcName=0xA8; link.current.pos.z=0;
    for(bool earlier:{false,true}) for(int mask:{0,1,2,3}){
        daLlift_c a;
        a.current.pos.y=560;
        a.mbDescendReady=a.mbIsDescending=0;
        a.mStartDelay=12;
        a.mbRiseWobble=1;
        rolls=tilts=0;
        for(int i=0;i<2;++i){
            ++stamp; tick=i;
            link.current.pos.x=(mask&(1<<i))?40.f:271.f;
            auto board=[&]{
                if(mask&(1<<i)) for(int repeat=0;repeat<2;++repeat)
                    rideCallBack(&a.bg,&a,&link);
            };
            if(earlier) board();
            a._execute();
            if(!earlier) board();
            if(!i) CHECK(a.mbDescendReady==(mask&1) && !a.mbPlayerRiding &&
                         a.mbRiseWobble && !rolls && !tilts && a.mStartDelay==12);
        }
        CHECK(a.mbDescendReady==bool(mask) && a.mStartDelay==11);
        CHECK(rolls==bool(mask&2) && tilts==bool(mask&2) && dt==.5f);
        // Only entry is sticky. A short visit cannot block descent at
        // the next poll once Link has left the 270-unit circle.
        if(mask==1) CHECK(a.mbIsDescending && a.current.pos.y==550);
        if(!mask || (earlier && (mask&2))) CHECK(!a.mbIsDescending);
        if(mask==1) {
            link.current.pos.x=40;
            tick=false;rideCallBack(&a.bg,&a,&link);
            tick=true;rideCallBack(&a.bg,&a,&link);
            CHECK(a.mbPlayerRiding && rolls==1 && tilts==1);
        }
    }
    // A genuine midpoint landing, then a two-unit departure. Poll the
    // current player on either side of the strict XZ boundary.
    for(bool earlier:{false,true}) for(float end:{269.f,270.f,271.f}){
        daLlift_c lift;
        lift.current.pos.y=560;
        lift.mbDescendReady=lift.mbIsDescending=0;
        lift.mStartDelay=12;
        link.current.pos.x=0; link.current.pos.z=269; link.current.pos.y=560;
        ++stamp; tick=false;
        if(earlier) rideCallBack(&lift.bg,&lift,&link);
        lift._execute();
        if(!earlier) rideCallBack(&lift.bg,&lift,&link);
        CHECK(lift.mbDescendReady && !lift.mbPlayerRiding && !lift.mbIsDescending);
        ++stamp; tick=true;
        link.current.pos.z=end; link.current.pos.y=559;
        lift._execute();
        CHECK(lift.mbIsDescending==(end>270) && lift.current.pos.y==(end>270?550:560));
        CHECK(lift.mStartDelay==11);
        if(end<=270){
            ++stamp; tick=false; lift._execute();
            link.current.pos.z=271;
            ++stamp; tick=true; lift._execute();
            CHECK(lift.mbIsDescending && lift.current.pos.y==550 && lift.mStartDelay==10);
        }
    }
    daLlift_c a,other;
    tick=false; a.mbDescendReady=0;
    rideCallBack(&other.bg,&a,&link);
    rideCallBack(&a.bg,&a,&crate);
    a.bg.used=false;rideCallBack(&a.bg,&a,&link);a.bg.used=true;
    mode=2; rideCallBack(&a.bg,&a,&link);
    mode=0; rideCallBack(&a.bg,&a,&link);
    mode=1; CHECK(!a.mbDescendReady && !a.mbPlayerRiding);
    player=saved;
}
}

struct { float mChainLength=1000,mLengthRange=400,mChainForce=.1f,mChainDamping=.9f,mRideForce=.005f; } l_HIO;
float balanceSquaredMagnitude(cXyz* a) { return a->x*a->x+a->z*a->z; }
float balanceSqrt(float x) { return std::sqrt(x); }
void balanceSubtract(cXyz* a,cXyz* d,cXyz* b) { d->set(a->x-b->x,a->y-b->y,a->z-b->z); }
void balanceScaleVector(cXyz* a,cXyz* b,float f) { b->set(a->x*f,a->y*f,a->z*f); }
void balanceAddVector(cXyz* a,cXyz* b,cXyz* c) { c->set(a->x+b->x,a->y+b->y,a->z+b->z); }
int balanceGetReverb(int) { return 0; }
void balanceStartSound(int,cXyz*,int,int) { ++sounds; }
struct BalanceQuat { float x=0,y=0,z=0,w=1; };
void balanceQuatSlerp(BalanceQuat* a,BalanceQuat* b,BalanceQuat* c,float t) {
    c->x=a->x+(b->x-a->x)*t;
}
#include "d/actor/fork_balance.h"
struct daBalancelift_c : Actor {
    s16 *mSharedWeight,*mSharedFlags,mIsSecond;
    float mChainLength=800,mVerticalSpeed=0;
    cXyz mChainPosition,mChainVelocity,mTargetChainPosition;
    cXyz mAnchorTop,mPivot,mPivotVelocity;
    BalanceQuat mSupportRotation,mPlatformRotation;
    float mesh=0,angle=0;
    void calc_quat() { mSupportRotation.x+=10; mPlatformRotation.x-=4; }
    void set_mtx() { mesh=mChainLength; angle=mSupportRotation.x+mPlatformRotation.x; mAnchorTop.x=9; }
    void calc_weight();
};
enum { BALANCE_STONE=1, BALANCE_AM2, BALANCE_NPC_OS, BALANCE_NPC_CB1 };
namespace cc_uty { enum { fpcNm_PLAYER_e=0xA8 }; }
struct BalancePlayer : Actor { int carried=-1; int getCarryActorID(){return carried;} };
static Actor stone;
bool balanceIsActor(Actor* a) { return a!=nullptr; }
Actor* balanceFindActor(u32,int* id) { return u32(*id)==stone.mBsPcId ? &stone : nullptr; }
#include "feedback.inc"
#include "weight.inc"

static void riderFeedback() {
    BalancePlayer link;
    link.mBsPcId=31; link.mProcName=cc_uty::fpcNm_PLAYER_e;
    link.current.pos={200,0,-100};
    stone.mBsPcId=32; stone.mProcName=BALANCE_STONE;
    stone.current.pos={-200,0,100};
    // Sign is selected per half. A half of positive load produces .46
    // velocity either way, but earlier force has longer to move the deck.
    for (int order : {0,1}) for (int mask : {0,1,2,3}) for (int opposed : {0,1,2}) {
        stamp+=4;
        s16 word=0,flags=0;
        daBalancelift_c pair[2]{};
        for(int i=0;i<2;++i) {
            auto& a=pair[i];
            a.mSharedWeight=&word; a.mSharedFlags=&flags; a.mIsSecond=i;
            a.mBsPcId=11+i;
        }
        link.carried=opposed==2 ? 32 : -1;
        float force[2]{};
        for(int k=0;k<2;++k,++stamp) {
            tick=k;
            if (mask & (1<<k)) {
                for (int repeat=0;repeat<2;++repeat)
                    ride_call_back(nullptr,&pair[0],&link);
                if (opposed) ride_call_back(nullptr,&pair[1],&stone);
                if (opposed!=1) force[k]=.92f;
            }
            for(int j=0;j<2;++j) {
                int side=j^order;
                auto& a=pair[side];
                if(!k) {
                    fork60::balance::midpoint(&a);
                    if (j==0 && (mask&1)) ride_call_back(nullptr,&pair[0],&link);
                    CHECK(a.mesh==800+(side?-.375f:.375f)*force[0]);
                    CHECK(!a.mPivotVelocity.x && !word && !flags);
                } else {
                    a.calc_weight();
                    const float sign=side?-1.f:1.f;
                    CHECK(a.mVerticalSpeed==sign*.5f*(force[0]+force[1]));
                    CHECK(a.mChainLength==800+sign*(.625f*force[0]+.375f*force[1]));
                    const float duration=.5f*((mask&1)+(mask>>1));
                    CHECK(a.mPivotVelocity.x==(side&&!opposed?0:sign*duration));
                    CHECK(a.mPivotVelocity.z==-.5f*a.mPivotVelocity.x);
                }
            }
        }
        CHECK(!word && !flags);
    }
    // A late callback cannot change only one of the two consumers.
    stamp+=4;
    daBalancelift_c a{},b{};
    b.mIsSecond=1; b.mBsPcId=12;
    s16 word=0,flags=0;
    a.mSharedWeight=b.mSharedWeight=&word; a.mSharedFlags=b.mSharedFlags=&flags;
    tick=false;
    fork60::balance::midpoint(&a);
    ride_call_back(nullptr,&a,&link);
    fork60::balance::midpoint(&b);
    CHECK(a.mesh==800 && b.mesh==800);
    ++stamp; tick=true;
    b.calc_weight(); a.calc_weight();
    CHECK(a.mVerticalSpeed==.46f && b.mVerticalSpeed==-.46f);
    // A whole-frame stone reported after the lift is owed two halves.
    // Its re-entry after an empty pair must not revive an old load.
    for(int visit=0;visit<2;++visit) {
        stamp+=4;
        a.mPivotVelocity={}; a.mChainLength=800; a.mVerticalSpeed=0;
        a.calc_weight(); b.calc_weight();
        dt=1; ride_call_back(nullptr,&a,&stone); dt=.5f;
        tick=false; ++stamp; fork60::balance::midpoint(&a);
        CHECK(a.mesh==800+.375f*.92f);
        tick=true; ++stamp; a.calc_weight(); b.calc_weight();
        CHECK(a.mVerticalSpeed==.92f && a.mPivotVelocity.x==-1.f);
        ++stamp; tick=false;
        CHECK(!fork60::balance::feedback.sample(&a,stamp).weight);
    }
    a.mPivotVelocity.x=.5f;
    ++stamp; tick=false;
    mode=2; ride_call_back(nullptr,&a,&link);
    mode=0; ride_call_back(nullptr,&a,&link);
    CHECK(!word && a.mPivotVelocity.x==.5f);
    tick=true; ride_call_back(nullptr,&a,&link);
    CHECK(word==2 && a.mPivotVelocity.x==1.5f);
    mode=1; tick=false; stamp+=4;
}

float std_sqrtf(float x) { return std::sqrt(x); }
struct Mtx34 { float yaw=0,pitch=0; } matrix;
Mtx34* calc_mtx() { return &matrix; }
void cMtx_YrotS(Mtx34* m,s16 a) { *m={a*3.14159265f/32768,0}; }
void cMtx_XrotM(Mtx34* m,s16 a) { m->pitch=a*3.14159265f/32768; }
void mDoMtx_XrotS(Mtx34* m,s16 a) { *m={}; cMtx_XrotM(m,a); }
void MtxPosition(cXyz* a,cXyz* b) {
    float z=a->z*std::cos(matrix.pitch)+a->y*std::sin(matrix.pitch);
    *b={a->x*std::cos(matrix.yaw)+z*std::sin(matrix.yaw),
        a->y*std::cos(matrix.pitch)-a->z*std::sin(matrix.pitch),
        z*std::cos(matrix.yaw)-a->x*std::sin(matrix.yaw)};
}
s16 cM_atan2s(float a,float b) { return s16(std::atan2(a,b)*32768/3.14159265f); }
float bridge_getCos(s16 a) { return cM_ssin(a+16384); }
float wind_power() { return 1; }
s16 wind_y() { return 16384; }
struct br_s { float mSwayRate=1,mSagY=0,mDroopY=0; cXyz mCtrlPos,mRotation; };
struct bridge_class : Actor {
    s16 mWavePhaseH=32760,mWavePhaseV=0,mWaveStepH=100,mWaveStepV=500,mBrCount=3;
    float mSwingAmp=0,mWaveAmpH=0,mWaveAmpV=0;
};
#include "bridge.inc"

struct bwd_class {
    s16 mWaveSpeed=250;
    float mSandBaseY=600,mWaveStepRate=1,mSandDentDepth=-.75f;
    cXyz mSandDentCenter;
} controller,*boss=&controller;
struct bwdg_class {
    cXyz pos[0x1081]{},nrm[0x1081]{};
    float mWaveHeight[0x1081]{};
    s16 mWavePhase=32760;
    cXyz* getPos() { return pos; }
    cXyz* getNrm() { return nrm; }
};
cXyz waveNormal;
unsigned waveNormalInitialized;
void cXyz_mi(cXyz* a,cXyz* c,cXyz* b) { c->y=a->y-b->y; }
#include "sand.inc"

static void checkShapes(Act_c& wheel,s16 angle,int registrations) {
    const float x[5]={-993.54f,-616.86f,612.3f,995.28f,2.82f};
    const float y[5]={-325.78f,844.24f,847.55f,-320.43f,-1045.59f};
    const float s=cM_ssin(angle), c=cM_ssin(angle+16384);
    for(int i=0;i<5;++i) {
        auto& m=wheel.mMtx[i];
        auto& a=wheel.mGondolaCyl[i];
        auto& b=wheel.mGondolaCyl2[i];
        auto& h=wheel.mHangSph[i];
        CHECK(a.registrations==registrations && b.registrations==registrations && h.registrations==registrations);
        if(!registrations) continue;
        CHECK(a.radius==50 && a.height==195 && b.radius==50 && b.height==148 && h.radius==30);
        CHECK(a.center.x==m.x+100*cM_ssin(m.roll) && b.center.x==m.x+56*cM_ssin(m.roll));
        CHECK(a.center.y==m.y-100*cM_ssin(m.roll+16384) && b.center.y==m.y-56*cM_ssin(m.roll+16384));
        CHECK(a.center.z==m.z-135 && b.center.z==m.z+127);
        CHECK(h.center.x==x[i]*c-y[i]*s && h.center.y==x[i]*s+y[i]*c && h.center.z==37.63f);
    }
}
// The wheel advances by the incoming speed, then accelerates. Short angles
// truncate at the half step. Gondolas counterrotate and follow a separate wave.
static void checkWheel(Act_c& wheel,int half) {
    const s16 angle=s16(32760+43*half/2);
    constexpr double unit=3.141592653589793/32768;
    const s16 wave=s16(380*std::sin((32700+250*half)*unit));
    const double c=std::cos(angle*unit), s=std::sin(angle*unit);
    const double x[]={.56,1026.17,634.42,-633.3,-1025.04,0};
    const double y[]={1078.13,332.98,-872.69,-872.69,332.98,0};
    for(int i=0;i<6;++i) {
        const auto& m=wheel.mMtx[i];
        const auto& model=wheel.models[i].mBaseTransformMtx;
        CHECK(wheel.bg[i].moves==half && wheel.bg[i].now==m.x);
        CHECK(model.x==m.x && model.y==m.y && model.z==m.z && model.roll==m.roll);
        // Float angle conversion and trig on a radius below 1100 units.
        CHECK(std::abs(m.x-(x[i]*c-y[i]*s))<.001 && std::abs(m.y-(x[i]*s+y[i]*c))<.001);
        CHECK(m.z==(i==5 ? 0.f:162.68f) && m.roll==(i==5 ? angle:wave));
    }
    checkShapes(wheel,angle,half);
}
int main() {
    riderFeedback();
    constexpr double interval = 1 / hybridReference::designHz;
    {
        // FORK: one passenger on any gondola holds the entire wheel.
        passengers=fork60::passengers::Mixed;
        Act_c mixed;
        daLlift_c occupied;
        occupied.current.pos.y=100;
        mixed._execute(); occupied._execute();
        CHECK(!mixed.bg[0].moves && !occupied.bg.moves && mark==11);
        tick=true;
        mixed._execute(); occupied._execute();
        CHECK(mixed.bg[0].moves>0 && occupied.bg.moves>0 && occupied.current.pos.y==90);
        tick=false; passengers=0; sounds=bits=0;
    }
    Act_c wheel;
    mode=2;
    tick=true;
    ride_call_back(&wheel.bg[3],&wheel,&player);
    CHECK(!wheel.mRideState[3]);
    tick=false;
    wheel._execute();
    CHECK(!wheel.bg[0].moves && mark==11);
    checkShapes(wheel,0,0);
    mode=1;
    wheel._execute();
    player.current.pos.x=18;
    ride_call_back(&wheel.bg[3],&wheel,&player);
    CHECK(mark!=11 && dt==.5f && !swaps);
    CHECK(!wheel.mRideState[3] && !sounds && !bits && !wheel.events);
    checkWheel(wheel,1);
    const float middle=wheel.bg[3].now;
    tick=true;
    ride_call_back(&wheel.bg[3],&wheel,&player);
    CHECK(wheel.mRideState[3] && !wheel.mRideState[2] && wheel.mRidePos.x==18);
    wheel._execute();
    CHECK(wheel.mRotSpeed==44);
    CHECK(wheel.mRotAngle==s16(32760+43) && wheel.bg[3].old==middle);
    CHECK(wheel.leanBase==gondolaOffsets[3].x*cM_ssin(s16(32760+16384))-gondolaOffsets[3].y*cM_ssin(32760));
    CHECK(wheel.mGondolaWaveTimer==s16(32700+500) && dt==.5f && !swaps);
    CHECK(sounds==1 && bits==1 && wheel.events==1);
    checkWheel(wheel,2);
    tick=false;
    held=true; // Link is held on a different actor
    Act_c unrelated;
    unrelated._execute();
    CHECK(unrelated.bg[0].moves>0);
    checkWheel(unrelated,1);
    Act_c high;
    high.current.pos.y=3000;
    high._execute();
    CHECK(high.bg[0].moves>0);
    checkShapes(high,0,0);
    // At zero angle gondola 0 sits 1078.13 above the hub. Its two
    // cylinders are eligible through y=1820 inclusive. Cross the cutoff
    // between steps in each direction and check for stale registration.
    for(int direction : {-1,1}) {
        Act_c edge;
        edge.mRotAngle=0;
        edge.mRotSpeed=0;
        for(int phase=0;phase<2;++phase) {
            tick=phase==1;
            const bool onEdge=(phase==0)==(direction==1);
            edge.current.pos.y=1820.f-1078.13f+(onEdge ? 0.f : .125f);
            const int before=edge.mGondolaCyl[0].registrations;
            edge._execute();
            CHECK(edge.mMtx[0].y==(onEdge ? 1820.f : 1820.125f));
            CHECK(edge.mGondolaCyl[0].registrations==before+int(onEdge));
            CHECK(edge.mGondolaCyl2[0].registrations==before+int(onEdge));
        }
        tick=false;
    }
    for(int i=0;i<6;i++) {
        Act_c control;
        mode=i==0 ? 0:1;
        control.bg[4].used=i!=1;
        control.mEventState=i==2;
        held=i==3;
        passengers=held ? fork60::passengers::PlayerHeld : fork60::passengers::Clear;
        control.mRotState=i==4 ? 0:1;
        if(i==5) { steps=4; dt=.25f; }
        control._execute();
        CHECK(!control.bg[0].moves && !control.events);
        checkShapes(control,0,0);
        tick=true;
        control._execute();
        CHECK(control.bg[0].moves>0 && control.events==1);
        if(i==4) CHECK(control.mRotState==6 && control.mRotAngle==0x1800);
        tick=false; held=false; steps=2; dt=.5f;
    }
    leafTest::run();
    daLlift_c pad;
    constexpr float start=560;
    pad.current.pos.y=start;
    sounds=0;
    int frames=0;
    // MoveDownLift chooses one bounded displacement per stock tick. Split
    // that displacement, including the last partial step. Round the stock
    // multiply and subtract to float. Only the midpoint can need rounding.
    float previous=start;
    while(previous>0) {
        const float travel=std::min(previous,std::clamp(previous*.1f,5.f,10.f));
        const float end=previous-travel;
        const double half=(double(previous)+end)/2;
        const double ulp=std::nextafter(previous,INFINITY)-previous;
        const int moves=pad.bg.moves, effects=pad.effects;
        tick=false; mode=2; pad._execute();
        CHECK(pad.bg.moves==moves && pad.effects==effects);
        mode=1; pad._execute();
        CHECK(pad.bg.moves==moves+1 && pad.bg.now==pad.visual && std::abs(pad.bg.now-half)<=ulp/2);
        CHECK(pad.effects==effects && !pad.e.plays && sounds==int(frames>0));
        const float midpoint=pad.bg.now;
        tick=true; pad._execute();
        ++frames;
        CHECK(pad.bg.moves==moves+2 && pad.bg.old==midpoint && pad.bg.now==end);
        CHECK(pad.current.pos.y==end && pad.visual==end && !swaps && dt==.5f);
        CHECK(pad.effects==effects+1 && pad.e.plays==int(end==0) && sounds==1);
        CHECK(pad.mbIsDescending==int(end>0));
        previous=end;
    }
    CHECK(pad.bg.now==0 && !pad.mbIsDescending && pad.e.plays==1 && sounds==1);
    CHECK(frames==63);
    pad.mbDescendReady=0;
    tick=false; pad._execute();
    tick=true; pad._execute();
    CHECK(pad.bg.now==0 && pad.e.plays==1 && sounds==1);
    tick=false;
    pad.mbIsDescending=pad.mbPlayerRiding=1;
    const int moves=pad.bg.moves;
    pad._execute();
    CHECK(pad.bg.moves==moves && mark==11);
    for(int order=0;order<2;order++) for(s16 load=-2;load<=2;load++) {
        s16 weight=load,flags=0;
        daBalancelift_c pair[2]{};
        for(int i=0;i<2;i++) {
            auto& a=pair[i^order];
            a.mSharedWeight=&weight; a.mSharedFlags=&flags; a.mIsSecond=i^order;
            tick=false;
            const int oldSounds=sounds;
            const s16 saved=flags;
            const float endSpeed=load==0 ? 0.f : ((load>0)==!a.mIsSecond ? .92f : -.92f);
            fork60::balance::midpoint(&a);
            CHECK(weight==load && flags==saved && a.mSharedWeight==&weight && a.mSharedFlags==&flags);
            CHECK(a.mesh==800.f+.375f*endSpeed && a.angle==3 && a.mAnchorTop.x==0);
            CHECK(a.mChainLength==800.f && a.mVerticalSpeed==0 && sounds==oldSounds);
            tick=true;
            a.calc_weight();
            CHECK(weight==(i?0:load) && flags==(i?0:1<<order));
        }
        CHECK(pair[0].mVerticalSpeed==-pair[1].mVerticalSpeed);
        CHECK(std::abs(pair[0].mVerticalSpeed-(load>0?.92f:load<0?-.92f:0.f))<1e-6f);
    }
    {
        s16 load=1, flags=2;
        daBalancelift_c a{};
        a.mSharedWeight=&load; a.mSharedFlags=&flags; a.mVerticalSpeed=5;
        const int before=sounds;
        tick=false;
        fork60::balance::midpoint(&a);
        CHECK(sounds==before && load==1 && flags==2 && a.mVerticalSpeed==5);
        CHECK(std::abs(a.mesh-(802.5f+.375f*(6*.92f-5)))<.0001f);
        tick=true;
        a.calc_weight();
        CHECK(sounds==before+1 && !load && !flags && a.mChainLength==800+6*.92f);
    }
    std::printf("Hybrid surface fixtures passed, leaf descent completed in %.3f s\n",frames*interval);

    // Whole-step bridge and sand calculations. Compatibility evidence only.
    dt=1;
    bridge_class bridge;
    br_s planks[3];
    planks[1].mCtrlPos.z=75;
    planks[2].mCtrlPos.z=150;
    control1(&bridge,planks);
    CHECK(bridge.mWavePhaseH==s16(32860) && bridge.mWavePhaseV==500);
    auto p=planks[1].mCtrlPos;
    CHECK(p.x>4 && p.x<6 && std::abs(std::hypot(p.x,p.z)-75)<.001f);
    bwdg_class sand;
    wave_cont(&sand,0);
    CHECK(sand.mWavePhase==s16(33010) && sand.mWaveHeight[0]==-9 && sand.pos[0x1080].y==591);
    CHECK(sand.nrm[0x103f].y>0 && sand.nrm[0x1040].y==0);
    wave_cont(&sand,0);
    CHECK(sand.mWaveHeight[0]==-18 && sand.pos[0].y==582);
    std::puts("Whole-step bridge and sand compatibility passed");
}
