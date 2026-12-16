// FORK: see hybrid_surfaces.ps1. Actual actor functions, host math and
// instrumented engine services. No guest memory, assets or game binary.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <utility>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"%d: %s\n",__LINE__,#x); std::exit(1); } } while (0)
using f32=float; using u32=unsigned; using s32=int; using s16=short;
using s8=signed char; using u8=unsigned char; using BOOL=int;
constexpr int TRUE=1;
template<class T> using be=T;
struct cXyz {
    float x=0,y=0,z=0;
    void set(float a,float b,float c) { *this={a,b,c}; }
    void copy(const cXyz& p) { *this=p; }
};
struct Place { cXyz pos,angle; int roomNo=0; };
struct Actor { unsigned mBsPcId=11; Place current,home; } player;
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
struct Quaternion {};
struct LeafEmitter { int plays=0; void playCreateParticle() { ++plays; } };
int dComIfGp_getReverb(int) { return 0; }
void seStartLevel(int,cXyz*,int,int) { ++sounds; }
void getParticleColors(LeafColor*,LeafColor*) {}
void colorEmitter(LeafEmitter**,LeafColor*) {}
void cCcS_Set(cCcS*,void*) {}
void mDoMtx_quatSlerp(Quaternion*,Quaternion*,Quaternion*,float) {}
void copyRotation(Quaternion*,Quaternion*) {}
float fopAcM_searchActorDistanceXZ(Actor*,Actor*) { return 271; }
void resetRotation(Actor*) {}
struct daLlift_c : Actor {
    J3DModel model,*mpModel=&model;
    dBgW bg,*mpBgW=&bg;
    LeafEmitter e,*mEmitter1=nullptr,*mEmitter3=&e,*mEmitter4=nullptr;
    Quaternion mCurrentRotation,mTargetRotation;
    cXyz eyePos;
    struct { void SetC(cXyz*) {} } mCyl;
    s16 mActorLifetimeFrameCount=0;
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

struct { float mChainLength=1000,mLengthRange=400,mChainForce=.1f,mChainDamping=.9f; } l_HIO;
float balanceSquaredMagnitude(cXyz* a) { return a->x*a->x+a->z*a->z; }
float balanceSqrt(float x) { return std::sqrt(x); }
void balanceSubtract(cXyz* a,cXyz* d,cXyz* b) { d->x=a->x-b->x; }
void balanceScaleVector(cXyz* a,cXyz* b,float f) { b->x=a->x*f; }
void balanceAddVector(cXyz* a,cXyz* b,cXyz* c) { c->x=a->x+b->x; }
int balanceGetReverb(int) { return 0; }
void balanceStartSound(int,cXyz*,int,int) { ++sounds; }
struct daBalancelift_c : Actor {
    s16 *mSharedWeight,*mSharedFlags,mIsSecond;
    float mChainLength=800,mVerticalSpeed=0;
    cXyz mChainPosition,mChainVelocity,mTargetChainPosition;
    void calc_weight();
};
#include "weight.inc"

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

static void checkShapes(Act_c& wheel,s16 angle,int count) {
    const float x[5]={-993.54f,-616.86f,612.3f,995.28f,2.82f};
    const float y[5]={-325.78f,844.24f,847.55f,-320.43f,-1045.59f};
    const float s=cM_ssin(angle), c=cM_ssin(angle+16384);
    for(int i=0;i<5;++i) {
        auto& m=wheel.mMtx[i];
        auto& a=wheel.mGondolaCyl[i];
        auto& b=wheel.mGondolaCyl2[i];
        auto& h=wheel.mHangSph[i];
        CHECK(a.registrations==count && b.registrations==count && h.registrations==count);
        if(!count) continue;
        CHECK(a.radius==50 && a.height==195 && b.radius==50 && b.height==148 && h.radius==30);
        CHECK(a.center.x==m.x+100*cM_ssin(m.roll) && b.center.x==m.x+56*cM_ssin(m.roll));
        CHECK(a.center.y==m.y-100*cM_ssin(m.roll+16384) && b.center.y==m.y-56*cM_ssin(m.roll+16384));
        CHECK(a.center.z==m.z-135 && b.center.z==m.z+127);
        CHECK(h.center.x==x[i]*c-y[i]*s && h.center.y==x[i]*s+y[i]*c && h.center.z==37.63f);
    }
}
int main() {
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
        CHECK(mixed.bg[0].moves==1 && occupied.bg.moves==1 && occupied.current.pos.y==90);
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
    ride_call_back(&wheel.bg[3],&wheel,&player);
    CHECK(!wheel.mRideState[3]);
    CHECK(mark!=11 && dt==.5f && !swaps && !sounds && !bits && !wheel.events);
    checkShapes(wheel,s16(32760+21),1);
    CHECK(wheel.mRotAngle==32760 && wheel.mGondolaWaveTimer==32700);
    auto xAt=[](int i,int angle) {
        return gondolaOffsets[i].x*cM_ssin(angle+16384)-gondolaOffsets[i].y*cM_ssin(angle);
    };
    for(int i=0;i<6;++i) {
        CHECK(wheel.bg[i].moves==1 && wheel.bg[i].now==xAt(i,32760+21));
        CHECK(wheel.models[i].mBaseTransformMtx.x==wheel.bg[i].now);
        CHECK(wheel.mMtx[i].roll==(i==5?s16(32760+21):s16(380*cM_ssin(s16(32700+250)))));
    }
    tick=true;
    player.current.pos.x=18;
    ride_call_back(&wheel.bg[3],&wheel,&player);
    CHECK(wheel.mRideState[3] && !wheel.mRideState[2] && wheel.mRidePos.x==18);
    wheel._execute();
    CHECK(wheel.leanBase==xAt(3,32760) && wheel.mRotSpeed==44 && wheel.mRotAngle==s16(32760+43));
    CHECK(wheel.mGondolaWaveTimer==s16(32700+500) && dt==.5f && !swaps);
    CHECK(sounds==1 && bits==1 && wheel.events==1);
    checkShapes(wheel,wheel.mRotAngle,2);
    for(int i=0;i<6;++i) {
        CHECK(wheel.bg[i].moves==2 && wheel.bg[i].old==xAt(i,32760+21));
        CHECK(wheel.bg[i].now==xAt(i,32760+43));
        CHECK(wheel.mMtx[i].roll==(i==5?wheel.mRotAngle:wheel.mGondolaWaveAngle));
    }
    tick=false;
    held=true; // Link is held on a different actor
    Act_c unrelated;
    unrelated._execute();
    CHECK(unrelated.bg[0].moves==1);
    checkShapes(unrelated,s16(32760+21),1);
    Act_c high;
    high.current.pos.y=3000;
    high._execute();
    CHECK(high.bg[0].moves==1);
    checkShapes(high,0,0);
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
        CHECK(control.bg[0].moves==1 && control.events==1);
        if(i==4) CHECK(control.mRotState==6 && control.mRotAngle==0x1800);
        tick=false; held=false; steps=2; dt=.5f;
    }
    daLlift_c pad;
    float expected=560;
    pad.current.pos.y=expected;
    sounds=0;
    int frames=0;
    while(expected>0 && frames<100) {
        float start=expected;
        dt=1;
        cLib_addCalc(&expected,0,.1f,10,5);
        dt=.5f;
        tick=false; mode=2; pad._execute();
        CHECK(pad.bg.moves==frames*2);
        mode=1; pad._execute();
        CHECK(pad.current.pos.y==start && pad.visual==start+(expected-start)*.5f);
        CHECK(pad.bg.now==pad.visual && pad.bg.moves==frames*2+1 && !pad.e.plays && pad.effects==frames);
        tick=true; pad._execute();
        ++frames;
        CHECK(pad.bg.moves==frames*2 && pad.current.pos.y==expected && pad.bg.now==expected);
        CHECK(pad.effects==frames && pad.mActorLifetimeFrameCount==frames && !swaps && dt==.5f);
    }
    CHECK(expected==0 && !pad.mbIsDescending && pad.e.plays==1 && sounds==1);
    tick=false;
    pad.mbIsDescending=pad.mbPlayerRiding=1;
    pad._execute();
    CHECK(pad.bg.moves==frames*2 && mark==11);
    for(int order=0;order<2;order++) for(s16 load=-2;load<=2;load++) {
        s16 weight=load,flags=0;
        daBalancelift_c pair[2]{};
        for(int i=0;i<2;i++) {
            auto& a=pair[i^order];
            a.mSharedWeight=&weight; a.mSharedFlags=&flags; a.mIsSecond=i^order;
            a.calc_weight();
            CHECK(weight==(i?0:load) && flags==(i?0:1<<order));
        }
        CHECK(pair[0].mVerticalSpeed==-pair[1].mVerticalSpeed);
        CHECK(std::abs(pair[0].mVerticalSpeed-(load>0?.92f:load<0?-.92f:0.f))<1e-6f);
    }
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
    std::printf("PASS: six wheel meshes, ten cylinders, five hanging points, %d descent intervals, paired weights, bridge wind and 4225 sand vertices\n",frames);
}
