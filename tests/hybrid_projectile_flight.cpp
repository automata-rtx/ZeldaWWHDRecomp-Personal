// Real projectile procedures with synthetic plane sweeps, water and CC results.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <unordered_map>
#include "hybrid_checks.h"
#include "hybrid_reference.h"
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
using s8=int8_t; using s16=int16_t; using s32=int32_t; using f32=float;
using BOOL=int;
constexpr int TRUE=1, FALSE=0;
template<class T> using be=T;
static u32 frame, mode;
namespace gabi {
template<class T> struct ptmf;
template<class T> struct Local {
    T v{};
    T* get(){ return &v; }
    T* operator->(){ return get(); }
    operator T*(){ return get(); }
};
// The actor and table used with offset arithmetic live in static storage.
static unsigned char* base;
u32 ea(const void* p){ return u32(uintptr_t(p)-uintptr_t(base)); }
template<class T> T* at(u32 p){
    if (p==0x101FF558) return reinterpret_cast<T*>(&frame);
    return reinterpret_cast<T*>(uintptr_t(base)+p);
}
template<class T> T load(u32 p){T v; std::memcpy(&v,at<void>(p),sizeof v); return v;}
template<class T> void store(u32 p,T v){std::memcpy(at<void>(p),&v,sizeof v);}
float fmuls_ppc(float x,float y){return x*y;}
float fadds_ppc(float x,float y){return x+y;}
float fsubs_ppc(float x,float y){return x-y;}
float fmadds(float x,float y,float z){return std::fma(x,y,z);}
float fnmsubs(float x,float y,float z){return std::fma(-x,y,z);}
int ftoi(float x){return int(x);}
}
using namespace gabi;
struct cXyz {
    float x{},y{},z{};
    void copy(const cXyz& p){*this=p;}
    void set(const cXyz& p){*this=p;}
    void set(float a,float b,float c){*this={a,b,c};}
};
struct csXyz { s16 x{},y{},z{}; };
struct Place { cXyz pos; csXyz angle; int roomNo{}; };
struct Matrix { float m[3][4]{}; } l_matrixStack;
struct J3DModel { Matrix mBaseTransformMtx; } model;
struct cBgS_PolyInfo {};
struct Line : cBgS_PolyInfo { struct { cXyz start,mEnd; } mLin; };
struct cM3dGPla { cXyz mNormal{0,0,-1}; } plane;
struct {
    float wall=1e9f, water=-1e9f;
    float bank=-1e9f, farBank=1e9f;
    int ice{};
    cXyz icePos;
    int lines{},sounds{},particles{},reg{},mass{},splashes{},deletes{},blur{},reflect{},aim{},roll{},catches{},stone{};
    int soundId{},particleId{},writes{};
    cXyz particlePos,ripplePos;
    u32 lockHit{},tag{},attached{},carried{},jointSticks{};
    bool moving{},removed{};
    cXyz start,end,from[8],to[8];
} world;
int dComIfG_Bgsp(){return 0;}
void dBgS_LinChk_Set(Line* l,cXyz* a,cXyz* b,void*){l->mLin={*a,*b};}
bool cBgS_LineCross(int,Line* l){
    auto a=l->mLin.start, b=l->mLin.mEnd;
    assert(world.lines<8);
    world.from[world.lines]=a;
    world.to[world.lines++]=b;
    if (b.z==a.z) return false;
    float t=(world.wall-a.z)/(b.z-a.z);
    if (t<0 || t>1) return false;
    l->mLin.mEnd.set(std::lerp(a.x,b.x,t),std::lerp(a.y,b.y,t),world.wall);
    return true;
}
void* dBgS_GetTriPla(int,void*){return &plane;}
int dBgS_GetAttributeCode(int,void*){return world.stone?3:0;}
int dBgS_GetMtrlSndId(int,void*){return 0;}
bool dBgS_ChkGrpInf(int,void*,int){return false;}
bool cBgS_ChkPolySafe(int,void*){return !world.removed;}
bool dBgS_ChkMoveBG(int,void*){return world.moving;}
extern "C" void wwhd_fork_attach(unsigned,unsigned){ ++world.attached; }
void dBgS_MoveBgTransPos(int,void*,bool,cXyz* p,csXyz* angle,csXyz* shape) {
    ++world.carried;
    p->x+=8;
    angle->y+=10;
    shape->y+=10;
}
float cM_ssin(int){return 0;}
float cM_scos(int){return 1;}
int cM_atan2s(float,float){return 0;}
namespace mDoMtx_stack_c {
void transS(float,float,float){}
Matrix* get(){return &l_matrixStack;}
}
void mDoMtx_ZXYrotM(Matrix*,int,int,int){}
void J3DModel_setBaseTRMtx(void*,Matrix*){}
void PSMTXCopy(Matrix*,Matrix*){}
#include "d/actor/d_a_arrow_t60.h"
#include "d/fork_hit_clock.h"
u32 wwhd_fork_hit_stop_steps;
constexpr u32 fopAcStts_NOPAUSE_e=0x20000;
#include "d/actor/d_a_boomerang_t60.h"
float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
extern "C" unsigned wwhd_fork_hybrid(){return mode;}
static std::unordered_map<unsigned,unsigned> tags;
static u32 switchAddress;
void wwhd_t60_latch_set(unsigned key,unsigned value){
    tags[key]=value;
    if (key==(switchAddress|3u) || key==(switchAddress|1u)) return;
    assert(value==wwhd_t60_step_counter);
    world.tag=key;
}
int wwhd_t60_latch_pending(unsigned key,unsigned value){return tags.count(key) && tags[key]==value;}
extern "C" int wwhd_t60_held(unsigned){return 0;}
void phase(unsigned k, unsigned m=1, unsigned n=2){
    ++wwhd_t60_step_counter;
    mode=m;
    wwhd_t60_steps=n;
    wwhd_t60_first=k==1;
    wwhd_t60_tick30=k==n;
    wwhd_t60_stepk=k;
    wwhd_t60_dt=1.f/n;
    if (k==1) ++frame;
}

void cXyz_mi(const cXyz* a,cXyz* r,const cXyz* b){r->set(a->x-b->x,a->y-b->y,a->z-b->z);}
void cXyz_pl(const cXyz* a,cXyz* r,const cXyz* b){r->set(a->x+b->x,a->y+b->y,a->z+b->z);}
void cXyz_ml(const cXyz* a,cXyz* r,float s){r->set(a->x*s,a->y*s,a->z*s);}
void PSVECAdd(cXyz* a,cXyz* b,cXyz* r){cXyz_pl(a,r,b);}
void PSVECSubtract(cXyz* a,cXyz* b,cXyz* r){cXyz_mi(a,r,b);}
void PSVECScale(cXyz* a,cXyz* b,float s){cXyz_ml(a,b,s);}
float vec_abs(const cXyz* a){return std::sqrt(a->x*a->x+a->y*a->y+a->z*a->z);}
float absXZ(float x,float z){return std::hypot(x,z);}
void C_VECReflect(cXyz* a,void*,cXyz* r){cXyz_ml(a,r,1/vec_abs(a));r->z=-r->z;++world.reflect;}
void cM3d_CalcVecZAngle(void*,csXyz*){}
enum : u32 { A_procMove=1,A_procStop_BG,A_procReturn,A_procWater,A_procStop_Actor };
struct ArrowWords { u32 x,y,z; };
struct ArrowCapsuleGeometry { cXyz mStart,mEnd; };
struct dCcD_GObjAt {
    cXyz mHitPos,mVec;
    int mRPrm{};
    s8 mEffCounter{};
    u8 pad[7]{}; // keep host tail padding out of the guest capsule offset
};
template<class T> struct Ref { T* ptr{}; T* get() const {return ptr;} };
struct Status { Ref<void> mp_actor; unsigned m_apid; };
struct dCcD_GObjInf {
    Ref<Status> mStts;
    struct { unsigned mType{}; } mObjAt;
    struct { unsigned mSPrm{},mRPrm{}; } mObjTg;
    dCcD_GObjAt mGObjAt;
    struct { unsigned mSPrm{},mRPrm{}; } mGObjTg;
};
using cCcD_Obj=dCcD_GObjInf;
struct fopAc_ac_c { u32 pad{},id=1,jntHit{}; s16 unused{},profile=0xbd; } player;
static fopAc_ac_c* hitOwner=&player;
bool fopAc_IsActor(fopAc_ac_c*){return true;}
float PSVECSquareMag(cXyz* p){return p->x*p->x+p->y*p->y+p->z*p->z;}
float std_sqrtf(float x){return std::sqrt(x);}
struct dPa_followEcallBack {};
struct daArrow_c {
    enum { TYPE_NORMAL,TYPE_FIRE,TYPE_ICE,TYPE_LIGHT };
    // Sweep reads the guest offsets for owner, current origin and capsule.
    u32 unused{},mBsPcId{};
    u8 beforeCurrent[0x314-8];
    Place current;
    u8 beforeCapsule[0x4b8-0x314-sizeof(Place)];
    struct : dCcD_GObjInf {
        u8 beforeGeometry[0x118-sizeof(dCcD_GObjInf)];
        ArrowCapsuleGeometry mCps[1];
        bool hit{};
        bool ChkAtHit(){return hit;}
        void ClrAtHit(){
            hit=false;
            mGObjAt.mRPrm&=~1;
            if (mGObjAt.mEffCounter>0) --mGObjAt.mEffCounter;
        }
    } mAtCps;
    Place old;
    cXyz speed{0,0,200},mImpactPos,mHitJointOffset,mAtHitPos;
    csXyz shape_angle,mHitAngle,mBlurAngle;
    float speedF{};
    int mWaterEffect{},mInWaterTimer{},mParameters{},mHitShakeTimer{},mHitJointIndex{},actor_status{};
    int mArrowType{},mFlewFar{},mDraw{},mbLinkReflect{},mbHitActor{},mBounceGround{};
    s16 mSpinSpeedX{};
    u32 mpAtHitActor{},mHitActorProcID{};
    bool mDeleteRequest{};
    float mNearestHitDist{};
    Line mLinChk;
    J3DModel* mpModel{};
    Matrix mModelMtx;
    struct { int i=-1,d=0; u32 f=A_procMove; } mCurrProcFunc;
    struct { struct { struct { int get(){return 0;} } v; } mpEmitter; } mBlurFollowCb;
    void setProc(u32 p){mCurrProcFunc.f=p;}
    void ShieldReflect(){speed.z=-speed.z;++world.reflect;}
    void createBlur(){++world.blur;}
    void setBlur(){++world.blur;}
    void setStopActorMatrix(){++world.jointSticks;}
    bool check_water_in();
    void _atHit(dCcD_GObjInf*,fopAc_ac_c*,dCcD_GObjInf*);
    BOOL procMove();
    BOOL procReturn();
    BOOL procWater();
    BOOL procStop_Actor();
    void dispatch();
} arrow;
int l_arrowColor[4]{};
void cM3dGCps_Set(ArrowCapsuleGeometry* c,cXyz* a,cXyz* b,float radius){
    assert(radius==5);
    world.start=c->mStart=*a;
    world.end=c->mEnd=*b;
}
void dComIfG_Ccsp_Set(void*){assert(mode || t60::tick30());++world.reg;}
void dCcMassS_Mng_Set(void*,int){assert(t60::tick30());++world.mass;}
void set_model_mtx(void*){}
void seStartCurrent(void*,int id,int){++world.sounds;world.soundId=id;}
void particle_setP1(int id,cXyz* p,csXyz* =nullptr){++world.particles;world.particleId=id;world.particlePos=*p;}
void dKy_arrowcol_chg_on(cXyz*,int){}
void dPa_followEcallBack_end(void*){}
void fopAcM_delete(void*){++world.deletes;}
u32 fopAcM_GetID(fopAc_ac_c* a){return a->id;}
u32 fopAcM_GetID(daArrow_c* a){return a->mBsPcId;}
bool fopAcM_SearchByID(u32 id){return id==player.id;}
template<class... T> void fopAcM_create(T...){assert(false);}
void fopAcM_createChild(int type,u32 parent,int kind,cXyz* p,int,csXyz*,void*,int,int){
    assert(type==0x1d9 && parent==arrow.mBsPcId && kind==daArrow_c::TYPE_ICE);
    ++world.ice;
    world.icePos=*p;
}
int fpcM_GetName(void*){return 0xA8;}
fopAc_ac_c* ArrowAtHitActor(void*){return hitOwner;}
int ArrowSearchJointHit(u32 joint,cXyz* point,csXyz*,cXyz* offset,csXyz*){
    if (joint==9) return -3;
    assert(joint==10);
    offset->copy(*point);
    return 7;
}
// procMove copies the joint offset as three words via guest addresses.
// Give its stack temporary an address in the fixture's static range.
u32 self(cXyz* p){
    if (p==&arrow.mHitJointOffset) return ea(p);
    static cXyz temporary;
    temporary=*p;
    return ea(&temporary);
}
u32 self(void* p){return ea(p);}
BOOL fopAcM_getWaterY(const cXyz* p,float* y){
    *y=world.water;
    return world.water!=-1e9f && p->z>=world.bank && p->z<=world.farBank;
}
template<class T> int waterEffect(T* a,int wet){
    float level;
    bool now=fopAcM_getWaterY(&a->current.pos,&level) && a->current.pos.y<=level;
    if (now!=wet) {++world.splashes;world.ripplePos=a->current.pos;}
    return now;
}
int daPy_lk_c_setItemWaterEffect(daArrow_c* a,int wet,int){return waterEffect(a,wet);}
#include "d/actor/d_a_arrow_hybrid.h"
#include "d/actor/fork_arrow_attachment.h"

struct Ptr { u32 v{}; void operator=(std::nullptr_t){v=0;} };
struct daBoomerang_blur_c { void copyBlur(void*,int){} };
struct daBoomerang_c {
    u8 padding[0x26280];
    cXyz mTargetPos;
    u8 rest[0x26400-0x26280-sizeof(cXyz)];
    Line mLinChk;
    Place current,old;
    csXyz shape_angle;
    cXyz eyePos;
    Ptr mpModel,mLockActors[5];
    u32 mLockActorIDs[5]{};
    u32 mBsPcId{},mProcTarget{},mParameters{};
    int mCatchAndDelete{},mIsReturning{},mJustHit{},mCancelFlg{},mInWater{};
    int mCurLockIdx{},mLockCnt{},mFreeFlyOut{},mThirdPerson{},mProcSelector{},mProcAdjust{};
    s16 mModelRotY{},mModelRotZ{};
    float speedF{};
    struct { struct { int mHitCallback{},mRPrm{}; } mGObjAt; } mCps;
    daBoomerang_blur_c mBlur;
    void setAimPos(){++world.aim;}
    void resetLockActor();
    void checkBgHit(cXyz*,cXyz*);
    BOOL procMove();
} boom;
static_assert(offsetof(daBoomerang_c,mLinChk)==0x26400);
static_assert(offsetof(daBoomerang_c,mTargetPos)==0x26280);
struct boomerangGameInfo_c {
    struct { struct {int mMode{};} mEvtCtrl; Ptr mpPlayerPtr[1],mParticle; } play;
} game;
struct {float mValues[8192][2];} l_sinCosTable;
struct {u32 procWait=7;} boomerangTU;
u32 l_offsetInitialized, fpcM_ERROR_PROCESS_ID_e=~0u;
float l_zero, l_turnScale, l_turnThreshold, l_turnFactor, l_turnAcceleration;
float l_turnBase=0x4000, l_normalizeThreshold=.001f, l_sightAlphaRange=5;
template<class T> T& boomerangBits(float& x){return reinterpret_cast<T&>(x);}
void* dComIfGp_get(){return &game;}
void boomerang_setLineCheck(void* l,cXyz* a,cXyz* b,void* p){dBgS_LinChk_Set((Line*)l,a,b,p);}
bool boomerang_lineCross(void*,void* l){return cBgS_LineCross(0,(Line*)l);}
template<class... T> void boomerang_setParticle(T...){++world.particles;}
int boomerang_getMaterialSound(void*,void*){return 0;}
int boomerang_getReverbRegister(int){return 0;}
void boomerang_startSound(int,cXyz*,int,int){++world.sounds;}
void boomerang_startSound_s32_cXyzPtr_s32_s32(int,cXyz*,int,int){}
void boomerang_deleteActor(void*){++world.deletes;}
bool boomerang_returnBoomerang(void*){++world.catches;return true;}
void boomerang_subtractVector(cXyz* a,cXyz* r,cXyz* b){cXyz_mi(a,r,b);}
float boomerang_squareMagnitude(cXyz* p){return p->x*p->x+p->y*p->y+p->z*p->z;}
float boomerang_squareRoot(float x){return std::sqrt(x);}
void boomerang_divideVector(cXyz* p,cXyz* r,float v){cXyz_ml(p,r,1/v);}
s16 boomerang_atan2s(float x,float z){return s16(std::lround(std::atan2(x,z)*32768/3.141592653589793));}
bool boomerang_checkAttackHit(void*){return world.lockHit!=0;}
u32 boomerang_getHitActor(void*){return world.lockHit;}
void boomerang_addCalcAngleS(s16*,int,int,int,int){assert(t60::dt()==1);++world.roll;}
void boomerang_translateMatrixInto(void*,float,float,float){}
void boomerang_rotateZXY(void*,int,int,int){}
void boomerang_rotateY(void*,int){}
void boomerang_setCapsuleGeometry(cXyz*,cXyz* a,cXyz* b,float){world.start=*a;world.end=*b;}
void boomerang_subtractVectorInto(cXyz*,cXyz*,cXyz*){}
void boomerang_setCollision(void*,void*){dComIfG_Ccsp_Set(nullptr);}
void boomerang_setMassCollision(void*,void*,int){dCcMassS_Mng_Set(nullptr,1);}
void boomerang_resetAttackHit(void*){}
int boomerang_setItemWaterEffect(daBoomerang_c* a,int wet,int){return waterEffect(a,wet);}
#include "d/actor/d_a_boomerang_hybrid.h"
#include "flight.inc"

struct ArrowPtmfView { s16 delta,index,high,mVtableOffset; };
struct ArrowDispatchVtable { struct {u32 adjustment,mpFunction;} mEntries[0x8000]; };
namespace gabi {
void call_ptr(u32 proc,void* object) {
    assert(object==&arrow);
    if (proc==A_procMove) arrow.procMove();
    else if (proc==A_procReturn) arrow.procReturn();
    else if (proc==A_procWater) arrow.procWater();
    else if (proc==A_procStop_Actor) arrow.procStop_Actor();
    else assert(false);
}
}
void daArrow_c::dispatch() {
#include "dispatch.inc"
}
static void arrowStep() {
    arrow.old=arrow.current;
    arrow.dispatch();
}
static void boomStep() {
    bm60::trailRestore(&boom);
    boom.old=boom.current;
    boom.procMove();
}
static void reset() {
    static unsigned serial;
    world={};
    tags.clear();
    hitOwner=&player;
    arrow={};
    arrow.mBsPcId=++serial;
    boom={};
    boom.mpModel.v=ea(&model);
    boom.mFreeFlyOut=1;
    boom.speedF=100;
    boom.mTargetPos.z=1500;
    boom.current.angle.y=0x4000; // steering must happen before the first sweep
}

static void stoppedArrow() {
    // The tip travels from 50 to 150. It reaches this plane after
    // (120-50)/200 of a tick. No new line or wall effect is due at close.
    enum Contact { Delete, Reflect, Behind, Stale, Reused, Miss, NearFirst, FarFirst, Block };
    for (auto kind : {Delete,Reflect,Behind,Stale,Reused,Miss,NearFirst,FarFirst,Block}) {
        reset();
        world.wall=120;
        world.moving=true;
        arrow.mArrowType=kind==Reflect ? daArrow_c::TYPE_LIGHT : daArrow_c::TYPE_FIRE;
        phase(1); arrowStep();
        assert(arrow.current.pos.z==70 && world.end.z==120 && world.reg==1 && !world.mass);
        assert(!world.sounds && !world.particles && !world.deletes && !world.reflect);
        if (kind==NearFirst || kind==FarFirst) {
            // A fast pass-through has already filled the nearest-hit
            // buffer. It cannot mask a farther, valid slow joint.
            arrow.mAtCps.hit=true;
            arrow.mbHitActor=true;
            arrow.mpAtHitActor=ea(&player);
            arrow.mHitActorProcID=1;
            arrow.mNearestHitDist=55;
            arrow.mAtHitPos.z=55;
        }
        world.wall=500;
        phase(2); arrowStep();
        assert(world.reg==2 && world.mass==1 && world.lines==1 && world.carried==1);
        assert(world.tag==ea(&arrow.mAtCps)+fork60::projectile::Stopped);
        const auto& segment=arrow.mAtCps.mCps[0];
        assert(segment.mStart.z==0 && segment.mEnd.z==120 && !segment.mEnd.x);
        assert(arrow.current.pos.z==70 && !arrow.current.pos.x && !arrow.shape_angle.y);
        assert(proc_is(&arrow,A_procMove) && !world.sounds && !world.particles && !world.deletes);
        // Closing CC callback. Try a joint, reflective shield, impossible
        // end-cap point, recycled target, recycled shot and genuine miss.
        player.jntHit=kind==NearFirst || kind==FarFirst ? 10 : 9;
        if (kind!=Miss) {
            dCcD_GObjInf target{};
            target.mGObjTg.mSPrm=kind==Reflect || kind==Block;
            arrow.mAtCps.hit=true;
            arrow.mAtCps.mGObjAt.mRPrm=target.mGObjTg.mSPrm;
            auto report=[&](float z) {
                arrow.mAtCps.mGObjAt.mHitPos.z=z;
                arrow._atHit(&arrow.mAtCps,&player,&target);
            };
            if (kind==FarFirst) report(110);
            report(kind==Behind?121:95);
            if (kind==NearFirst) report(110);
            if (kind==Stale) ++arrow.mHitActorProcID;
            if (kind==Reused) ++arrow.mBsPcId;
        }
        phase(1); arrowStep();
        if (kind==Delete) {
            assert(world.deletes==1 && !world.sounds && !world.particles && world.carried==1);
            phase(2); arrowStep();
            assert(world.deletes==1 && world.lines==1 && world.reg==2 && !world.sounds);
        } else if (kind==Reflect) {
            assert(world.reflect==1 && !world.sounds && !world.particles && world.carried==1);
            assert(world.reg==3 && world.start.z==45 && world.end.z==-105);
            assert(arrow.current.pos.z==-55 && !arrow.current.pos.x && !arrow.shape_angle.y);
            arrow.mAtCps.hit=false;
            phase(2); arrowStep();
            assert(world.reflect==1 && arrow.current.pos.z==-155 && world.end.z==-205);
        } else if (kind==Block) {
            assert(proc_is(&arrow,A_procReturn) && world.reg==2 && world.carried==1);
            assert(world.sounds==1 && !world.particles && !world.deletes);
            assert(arrow.current.pos.z==35 && arrow.speed.z==-20 && world.from[1].z==45);
        } else if (kind==NearFirst || kind==FarFirst) {
            assert(proc_is(&arrow,A_procStop_Actor) && world.jointSticks==1);
            assert(arrow.mHitJointOffset.z==95 && arrow.mHitJointIndex==7);
            assert(world.sounds==1 && !world.particles && !world.deletes && world.reg==2);
        } else if (kind==Reused) {
            assert(world.reg==3 && world.start.z==70 && world.end.z==220);
            assert(!world.deletes && !world.sounds && !world.particles);
        } else {
            assert(proc_is(&arrow,A_procStop_BG) && world.carried==2 && world.reg==2);
            assert(arrow.mImpactPos.x==16 && arrow.mImpactPos.z==120 && !world.deletes);
            assert(world.sounds==2 && world.particles==2 && !world.reflect);
        }
        player.jntHit=0;
    }
}

static void arrowFlight() {
    for (int half : {1,2}) for (bool removed : {false,true}) {
        reset();
        world.moving=true;
        world.wall=100*half;
        for (int k=1;k<=half;++k) { phase(k); arrowStep(); }
        assert(world.attached==1 && !world.carried);
        world.removed=removed;
        phase(3-half); arrowStep();
        if (half==1) {
            assert(!world.deletes && !world.sounds && !arrow.mImpactPos.x);
            assert(arrow.current.pos.z==50 && !arrow.shape_angle.y);
            assert(world.carried==unsigned(!removed));
            world.removed=false; // slot reuse cannot resurrect the surface
            phase(1); arrowStep();
        }
        if (removed) {
            assert(world.deletes==1 && !world.carried && !world.sounds);
        } else {
            const unsigned moves=3-half;
            assert(world.carried==moves && arrow.mImpactPos.x==8*moves && arrow.current.pos.x==8*moves);
            assert(arrow.mHitAngle.y==10*int(moves) && arrow.shape_angle.y==10*int(moves) && world.sounds==1);
            if (half==2) {
                // The new procedure is held, but its supporting mesh still moves.
                const int shake=arrow.mHitShakeTimer, registrations=world.reg;
                phase(2); arrowStep();
                assert(world.carried==2 && arrow.mImpactPos.x==16 && arrow.current.pos.x==16);
                assert(arrow.mHitAngle.y==20 && arrow.shape_angle.y==20);
                assert(arrow.mHitShakeTimer==shake && world.reg==registrations && world.sounds==1);
            }
        }
    }
    // First crossing with a 50-unit tip. An early wall vanishes before
    // the second poll. A whole-interval replay would miss it completely.
    for (float wall : {90.f,150.f,151.f,250.f,251.f,500.f}) {
        reset();
        world.wall=wall;
        for (unsigned k : {1u,2u}) {
            phase(k);
            arrowStep();
            const bool hit=wall<=100*k+50;
            assert(arrow.current.pos.z==(hit?wall-50:100*k));
            assert(world.reg==int(k) && world.mass==int(k/2));
            assert(world.lines==(wall<=150?1:int(k)));
            assert(world.start.z==0 && world.end.z==std::min(100.f*k+50,wall));
            if (hit) world.wall=1e9f;
        }
        if (wall>150) assert(world.from[1].z==100 && world.to[1].z==250);
        if (wall>250) {
            assert(proc_is(&arrow,A_procMove) && !world.sounds);
            assert(arrow.mBlurAngle.z==0x889 && world.blur==1);
        } else {
            assert(proc_is(&arrow,A_procMove) && !world.sounds && !world.particles);
            phase(1); arrowStep();
            assert(proc_is(&arrow,A_procStop_BG) && world.sounds==1 && world.reg==2);
            assert(arrow.mImpactPos.z==wall && arrow.mHitShakeTimer==40);
        }
    }
    for (float shield : {120.f,180.f,230.f}) {
        reset();
        phase(1);
        world.wall=210;
        arrow.mArrowType=daArrow_c::TYPE_LIGHT;
        arrowStep();
        assert(world.end.z==150 && !world.reflect);
        if (shield>150) {
            phase(2); arrowStep();
            assert(world.end.z==210 && !world.reflect);
        }
        // Inject even the impossible behind-wall server result.
        arrow.mAtCps.hit=true;
        arrow.mAtCps.mGObjAt.mRPrm=1;
        arrow.mAtCps.mGObjAt.mHitPos.z=shield;
        phase(shield>150?1:2);
        arrowStep();
        if (shield>210) {
            assert(world.reflect==0 && world.reg==2 && arrow.mImpactPos.z==210);
        } else {
            assert(world.reflect==1 && !world.sounds && arrow.speed.z==-200);
            assert(arrow.current.pos.z==shield-50-100);
            assert(world.start.z==shield-50 && world.end.z==world.start.z-150);
        }
    }
    for (float water : {-8.f,-15.f,-21.f}) {
        reset();
        world.water=water;
        arrow.speed.y=-20;
        for (unsigned k : {1u,2u}) {
            phase(k);
            const int prior=world.reg;
            arrowStep();
            const bool wet=water>=-10.f*k;
            if (!wet) {
                assert(!world.splashes && !proc_is(&arrow,A_procWater) && !arrow.mInWaterTimer);
                assert(world.reg==int(k));
                continue;
            }
            // A real clipped sweep can await a competing CC hit. Bound
            // that wait by the first execute after closing Move.
            // Clipping the tip at -8 gives (8.f/15)*150 = 80.00000763,
            // one float above the exact crossing. Root interpolation gives 80.
            const float z=-10*water;
            const bool clipped=world.reg==prior+1 && world.end.y==water &&
                std::abs(world.end.z-z)<=std::nextafter(z,INFINITY)-z;
            const bool pending=clipped && proc_is(&arrow,A_procMove) && !world.splashes && !arrow.mInWaterTimer;
            hybridCheck("arrow-water",pending || ((world.reg==prior || clipped) && world.splashes==1 &&
                        proc_is(&arrow,A_procWater) && arrow.mInWaterTimer==1),
                        "water=%g half=%u reg=%d tip y/z=%g/%g splashes=%d timer=%d",
                        water,k,world.reg,world.end.y,world.end.z,world.splashes,arrow.mInWaterTimer);
        }
        if (water>=-20) {
            phase(1); arrowStep();
            hybridCheck("arrow-water",world.splashes==1 && proc_is(&arrow,A_procWater) &&
                        arrow.mInWaterTimer==1 && !world.deletes,
                        "water=%g after CC splashes=%d timer=%d deletes=%d",
                        water,world.splashes,arrow.mInWaterTimer,world.deletes);
        }
    }
    for (float z : {-1.f,90.f,190.f,251.f}) {
        reset();
        player.jntHit=9;
        phase(1); arrowStep();
        if (z>150) { phase(2); arrowStep(); }
        arrow.mAtCps.hit=true;
        arrow.mAtCps.mGObjAt.mHitPos.z=z;
        phase(z>150?1:2); arrowStep();
        assert(world.deletes==(z>=0 && z<=250));
        if (world.deletes) assert(world.lines==1+(z>150));
        player.jntHit=0;
    }
    for (unsigned k : {1u,2u}) for (int stale : {0,1,2}) {
        reset();
        // A nearer joint and a wall share a half. A recycled actor or
        // stale joint pointer must not displace the real wall response.
        player.jntHit=9;
        world.wall=100*k+20;
        for (unsigned i=1;i<=k;++i) { phase(i); arrowStep(); }
        assert(!world.sounds && !world.deletes && world.end.z==world.wall);
        arrow.mAtCps.hit=true;
        arrow.mbHitActor=true;
        arrow.mpAtHitActor=ea(&player);
        arrow.mHitActorProcID=stale==1?2:1;
        arrow.mAtHitPos.z=100*k;
        if (stale==2) ++arrow.mBsPcId;
        phase(3-k); arrowStep();
        if (k==1 && stale==1) {
            assert(!world.sounds && !world.deletes && !arrow.mbHitActor);
            arrow.mAtCps.hit=false;
            phase(1); arrowStep();
        }
        assert(world.deletes==(stale==0) && world.sounds==(stale==1));
        player.jntHit=0;
    }
    // Large coordinates expose the repeated-rounding error. Compare each
    // half and design boundary to the single float sum at that elapsed time.
    reset();
    arrow.current.pos.set(500000,8,0);
    arrow.mImpactPos=arrow.current.pos;
    arrow.speed.set(13.1f,7.3f,199.1f);
    cXyz p=arrow.current.pos;
    for (unsigned i=0;i<50;++i) {
        world.lines=0;
        for (unsigned k : {1u,2u}) {
            phase(k); arrowStep();
            float t=k*.5f;
            assert(arrow.current.pos.x==p.x+t*13.1f);
            assert(arrow.current.pos.y==p.y+t*7.3f);
            assert(arrow.current.pos.z==p.z+t*199.1f);
        }
        p.set(p.x+13.1f,p.y+7.3f,p.z+199.1f);
    }
    reset();
    arrow.current.pos.z=24800;
    arrow.mFlewFar=1;
    arrow.current.pos.y=0;
    for (unsigned i=1;i<=6;++i) {
        phase(1+(i-1)%2);
        arrowStep();
        assert(arrow.current.pos.z==24800+100*i);
        const auto free=hybridReference::explicitArc(0,-2,-2,(i-4.)/2);
        if (i<=3) assert(arrow.current.pos.y==0 && arrow.speed.y==0);
        if (i>=4) assert(arrow.current.pos.y==free.position && arrow.speed.y==free.velocity);
        if (i<=4) assert(!world.deletes);
    }
    assert(world.deletes==1);
    reset();
    arrow.current.pos.z=25100;
    arrow.speed.z=-200;
    arrow.mFlewFar=1;
    for (unsigned k : {1u,2u}) {
        phase(k); arrowStep();
        assert(arrow.current.pos.z==25100-100*k && !arrow.current.pos.y && !arrow.speed.y);
    }
}

static void rebounds() {
    // The tip starts 50 ahead. Both stops finish CC at close. The first
    // execute after that Move already owns half a tick of return motion.
    for (float wall : {110.f,150.f,151.f,210.f,250.f,251.f}) {
        reset();
        world.wall=wall;
        world.stone=1;
        const float stop=wall-50;
        for (int k : {1,2}) {
            phase(k); arrowStep();
            const float z=std::min(100.f*k,stop);
            hybridCheck("arrow-rebound",proc_is(&arrow,A_procMove) && arrow.current.pos.z==z &&
                        arrow.current.pos.y==0 && arrow.speed.z==200 && arrow.speed.y==0 &&
                        !world.sounds && !world.particles && !world.deletes && world.reg==k &&
                        world.mass==k/2 && world.end.z==z+50 && world.lines==(stop<=100?1:k),
                        "wall=%g half=%d expected z=%g tip=%g got z=%g tip=%g sounds=%d",
                        wall,k,z,z+50,arrow.current.pos.z,world.end.z,world.sounds);
        }
        if (stop>200) continue; // near miss at the closing tip
        // Continue past the apex at t=9.5 so a missed interval also
        // shows up in the direction change and the descending sweeps.
        for (int i=1;i<=22;++i) {
            phase(1+(i-1)%2);
            world.lines=0;
            if (!proc_is(&arrow,A_procStop_BG)) arrowStep();
            // Stock response reverses 10% of 200 and adds its magnitude
            // to vy. All half-tick samples are exact binary fractions.
            const auto free=hybridReference::semiImplicitArc(0,20,-2,-100,.5*i);
            const auto previous=hybridReference::semiImplicitArc(0,20,-2,-100,.5*(i-1));
            const float z=stop-10*i;
            hybridCheck("arrow-rebound",proc_is(&arrow,A_procReturn) && arrow.mParameters==3 &&
                        arrow.current.pos.x==0 && arrow.current.pos.y==free.position && arrow.current.pos.z==z &&
                        arrow.speed.x==0 && arrow.speed.y==free.velocity && arrow.speed.z==-20 &&
                        arrow.shape_angle.x==s16(i*0x1600) && world.lines==1 &&
                        world.from[0].z==z+10 && world.to[0].z==z-5 && world.from[0].y==previous.position &&
                        world.to[0].y==free.position+.25*free.velocity,
                        "wall=%g return half=%d expected y/z/vy=%g/%g/%g got %g/%g/%g spin=%d sweeps=%d",
                        wall,i,free.position,z,free.velocity,arrow.current.pos.y,arrow.current.pos.z,
                        arrow.speed.y,arrow.shape_angle.x,world.lines);
            hybridCheck("arrow-rebound",world.sounds==1 && world.soundId==0x287A && world.particles==1 &&
                        world.particleId==0xC && world.particlePos.z==wall && !world.particlePos.y &&
                        !world.particlePos.x && arrow.mImpactPos.z==wall &&
                        world.reg==2 && world.mass==1 && !world.reflect && !world.deletes &&
                        !world.splashes && world.blur==i/2,
                        "wall=%g return half=%d sounds=%d particles=%d at z=%g reg=%d blur=%d expected blur=%d",
                        wall,i,world.sounds,world.particles,world.particlePos.z,world.reg,world.blur,i/2);
        }
    }
    reset();
    arrow.setProc(A_procReturn);
    arrow.mSpinSpeedX=200;
    arrow.speed={0,1,20};
    world.wall=12;
    phase(1); arrowStep();
    assert(world.reflect==1 && arrow.speed.z==-10 && arrow.current.pos.z==7);
    phase(2); arrowStep();
    assert(world.reflect==1 && arrow.current.pos.z==2 && arrow.speed.y==-1);
    assert(arrow.shape_angle.x==50 && world.blur==1);
}

static void boomerangFlight() {
    for (float wall : {20.f,50.f,51.f,100.f,101.f}) {
        reset();
        world.wall=wall;
        boom.mLockCnt=1;
        for (unsigned k : {1u,2u}) {
            phase(k);
            boomStep();
            const bool hit=wall<=50*k;
            assert(boom.current.pos.z==std::min(50.f*k,wall) && boom.current.pos.x==0);
            assert(boom.mIsReturning==hit && boom.mLockCnt==!hit);
            assert(world.sounds==hit && world.particles==hit && world.aim==1 && world.roll==1);
            assert(world.reg==int(k) && world.mass==int(k/2));
            assert(world.tag==ea(&boom)+0x262c8+(k==1?9:wall<=50?11:10));
            assert(world.start.z==0 && world.end.z==boom.current.pos.z);
            assert(boom.mModelRotY==-int(k)*0xf80);
            if (hit) world.wall=1e9f;
        }
        if (wall>50) assert(world.lines==2 && world.from[1].z==50 && world.to[1].z==100);
        else assert(world.lines==1);
        if (wall<=100) {
            boom.mTargetPos.z=-1000;
            phase(1); boomStep();
            assert(boom.current.pos.z==wall-50 && world.sounds==1);
        }
    }
    reset();
    phase(1); boomStep();
    boom.mCancelFlg=1;
    phase(2); boomStep();
    assert(boom.mIsReturning && !boom.mCancelFlg && !boom.mFreeFlyOut && boom.mJustHit);
    assert(world.aim==1 && world.reg==2 && world.start.z==0 && world.end.z==100);
    for (bool shield : {false,true}) {
        reset();
        boom.mLockCnt=1;
        boom.mLockActors[0].v=73;
        phase(1); boomStep();
        world.lockHit=shield?27:73;
        boom.mCps.mGObjAt.mRPrm=shield;
        phase(2); boomStep();
        assert(boom.mIsReturning && !boom.mLockCnt && boom.mJustHit);
        assert(world.end.z==50 && world.reg==2 && world.mass==1);
    }
    reset();
    phase(1); boomStep();
    boom.current.pos.z=300;
    phase(2); boomStep();
    assert(boom.current.pos.z==350 && world.start.z==300 && world.from[1].z==300);
    reset();
    boom.mIsReturning=1;
    boom.mTargetPos.z=190;
    phase(1); boomStep();
    assert(!world.catches && boom.current.pos.z==50);
    phase(2); boomStep();
    assert(world.catches==1 && boom.mProcTarget==boomerangTU.procWait && boom.current.pos.z==100);
    reset();
    phase(1); boomStep();
    ++boom.mBsPcId; // Same address, new live throw on the end step.
    boom.current.pos.z=400;
    phase(2); boomStep();
    assert(boom.current.pos.z==500 && world.start.z==400 && world.aim==2);
    reset();
    phase(1); world.water=1; boomStep();
    assert(boom.mInWater && world.splashes==1);
    phase(2); world.water=-1; boomStep();
    assert(!boom.mInWater && world.splashes==2);
    // A diagonal heading at sea coordinates. Each rounded location uses
    // the original multiply-add, independent of the first half's rounding.
    reset();
    const float s=std::sqrt(.5f);
    l_sinCosTable.mValues[0x2000>>3][0]=s;
    l_sinCosTable.mValues[0x2000>>3][1]=s;
    boom.current.pos.set(500000,0,500000);
    boom.mTargetPos.set(501000,0,501000);
    for (unsigned k : {1u,2u}) {
        phase(k); boomStep();
        const float expected=float(500000.+k*50.*s);
        assert(boom.current.pos.x==expected && boom.current.pos.z==expected);
        assert(world.to[k-1].x==expected && world.to[k-1].z==expected);
    }
}

#include "hybrid_arrow_water.h"

int main(){
    base=(unsigned char*)(uintptr_t(&model)-0x100000);
    l_sinCosTable.mValues[0][1]=1;
    l_sinCosTable.mValues[0x4000>>3][0]=1;
    l_sinCosTable.mValues[0x8000>>3][1]=-1;
    arrowFlight();
    stoppedArrow();
    rebounds();
    boomerangFlight();
    for (unsigned n : {1u,2u,4u}) {
        reset();
        for (unsigned k=1;k<=n;++k) {
            phase(k,0,n);
            arrowStep();
            boomStep();
            assert(world.reg==(k==n?2:0) && world.mass==world.reg);
        }
        assert(arrow.current.pos.z==200 && boom.current.pos.z==100 && world.aim==1);
    }
    arrowWater();
    arrowWaterWalls();
    narrowWater();
    shieldRebounds();
    pausedArrows();
    jointBeforeStone();
    return hybridResults();
}
