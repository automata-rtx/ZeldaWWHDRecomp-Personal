// Real execute, movement and ride functions with instrumented engine calls.
// Zero yaw here. Matrix doubles expose translation, tilt and scale separately.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include "hybrid_checks.h"
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::abort(); } } while (0)
using f32=float; using s16=short; using u16=unsigned short; using u32=unsigned;
using s32=int; using s8=signed char; using u8=unsigned char; using BOOL=int;
constexpr int TRUE=1, PROC_PLAYER=168;
template<class T> using be=T;
struct cXyz {
    float x=0,y=0,z=0;
    void set(float a,float b,float c) { *this={a,b,c}; }
    void copy(const cXyz& v) { *this=v; }
};
struct csXyz { s16 x=0,y=0,z=0; };
struct Place { cXyz pos; csXyz angle; int roomNo=0; };
struct fopAc_ac_c {
    u32 actor_status=0,actor_condition=0;
    int mProcName=0x5b;
    u32 mBsPcId=12;
    Place current,old,home;
    cXyz eyePos;
    csXyz shape_angle;
    cXyz scale{1,1,1},speed;
} player;
struct Mtx34 { float m[3][4]{}; };
struct dBgW {
    u32 m_id=6;
    bool ChkUsed(){return m_id<256;}
    Mtx34* base=nullptr;
    Mtx34 mesh{},old{};
    int moves=0;
};
float dt=.5f;
u32 mode=1,stamp=50,passengers=0;
bool tick=false;
int swaps=0;
u32 t60_step_counter(){return stamp;}
float t60_set_dt(float f){return std::exchange(dt,f);}
namespace t60 {
float dt(){return ::dt;}
unsigned steps(){return 2;}
bool tick30(){return tick;}
bool first_step(){return !tick;}
}
void t60py_swap_begin(){++swaps;}
void t60py_swap_end(){--swaps;}
std::unordered_map<u32,u32> latches;
void wwhd_t60_latch_set(u32 k,u32 id){latches[k]=id;}
int wwhd_t60_latch_pending(u32,u32);
namespace t60wc { u32 keyWhole(u32 a){return a|1u;} }
namespace t60objw {
template<class T> struct Logic { static constexpr int kOps=0; };
bool cbSkip(){return dt!=1 && !tick;}
bool fsOldEarlier(u32,cXyz*){return false;}
}
namespace t60w {
template<class T> struct Guard {
    float prev=dt;
    bool skip=dt!=1 && !tick,model=false;
    Guard(T* a,int){
        if(dt!=1)wwhd_t60_latch_set(t60wc::keyWhole(u32(uintptr_t(a))),a->mBsPcId);
        dt=1;
    }
    ~Guard(){dt=prev;}
};
}
namespace gabi {
template<class T> struct Local {
    T value{};
    T* get(){return &value;}
    T* operator->(){return get();}
    T& operator*(){return value;}
};
u32 ea(void* p){return u32(uintptr_t(p));}
int ftoi(float v){return int(v);}
float fmadds(float x,float y,float z){return std::fma(x,y,z);}
}
constexpr double pi=3.14159265358979323846;
float cM_ssin(int v){return float(std::sin((v&65528)*pi/32768));}
s16 cM_rad2s(float v){return s16(v*32768/pi);}
s16 cM_atan2s(float x,float z){return cM_rad2s(std::atan2(x,z));}
#define GABI_GAME_BUILD 1
#define GABI_T60 1
#include "d/actor/fork_rope_lifts.h"
#include "d/actor/fork_lift_wind.h"
unsigned wwhd_t60_exec_proc=0;
bool t60_held(u32){return false;}
int wwhd_t60_latch_pending(u32 k,u32 v){return latches.count(k)&&latches.at(k)==v;}
namespace gabi {
s16 profile;
template<class T> T load(u32 addr){
    if(addr==0x100e)return profile;
    if(addr==0x2004)return 97;
    CHECK(addr==0x32a || addr==0x132a);return 0;
}
}
#include "d/fork_passenger_motion.h"
extern "C" unsigned wwhd_fork_hybrid(){return mode;}
extern "C" unsigned wwhd_fork_passengers(unsigned,unsigned){return passengers;}
Mtx34 stack;
Mtx34* calc_mtx(){return &stack;}
void MtxTrans(float x,float y,float z,int add){
    if(!add)stack={};
    stack.m[0][3]+=x;stack.m[1][3]+=y;stack.m[2][3]+=z;
}
void MtxScale(float,float y,float,int){stack.m[1][1]=y;}
void MtxPush(){}
void MtxPull(){}
void MtxPosition(cXyz* p,cXyz* out){out->set(p->x+stack.m[0][3],p->y+stack.m[1][3],(stack.m[2][0]<0?-p->z:p->z)+stack.m[2][3]);}
void cMtx_YrotS(Mtx34*,int v){stack={};stack.m[2][0]=s16(v)==-32768?-1:1;}
void cMtx_YrotM(Mtx34*,int){}
void cMtx_XrotM(Mtx34* m,int v){m->m[0][0]+=v;}
void cMtx_ZrotM(Mtx34* m,int v){m->m[2][2]+=v;}
#define mDoMtx_YrotS cMtx_YrotS
#define mDoMtx_YrotM cMtx_YrotM
#define mDoMtx_XrotM cMtx_XrotM
#define mDoMtx_ZrotM cMtx_ZrotM
void PSMTXCopy(Mtx34* m,Mtx34* d){*d=*m;}
void dBgW_Move(dBgW* b){b->old=b->mesh;b->mesh=*b->base;++b->moves;}
void cXyz_mi(cXyz* a,cXyz* d,cXyz* b){d->set(a->x-b->x,a->y-b->y,a->z-b->z);}
void cXyz_pl(cXyz* a,cXyz* d,cXyz* b){d->set(a->x+b->x,a->y+b->y,a->z+b->z);}
void cXyz_ml(cXyz* a,cXyz* d,float k){d->set(a->x*k,a->y*k,a->z*k);}
void csXyz_pl(csXyz* a,csXyz* b,csXyz* d){*d={s16(a->x+b->x),s16(a->y+b->y),s16(a->z+b->z)};}
#define mflftAddAngles csXyz_pl
void cLib_addCalc2(float* p,float v,float k,float cap){CHECK(dt==1);*p+=std::clamp((v-*p)*k,-cap,cap);}
void cLib_addCalc0(float* p,float k,float cap){cLib_addCalc2(p,0,k,cap);}
void cLib_addCalcAngleS2(s16* p,s16 v,int div,int cap){CHECK(dt==1);*p+=std::clamp(s16(v-*p)/div,-cap,cap);}
#define std_sqrtf std::sqrt
#define std_fabsf std::fabs
#define fabsf_ std::fabs
float REG0F(int){return 0;}
float REG_F(int,int){return 0;}
int REG0_S(int){return 0;}
#define REG0_F REG0F
int fpcM_GetName(fopAc_ac_c*){return PROC_PLAYER;}
float CPad_GET_STICK_POS_X(int){return 0;}
float CPad_GET_STICK_POS_Y(int){return 0;}
struct Model {Mtx34 pose;void setBaseTRMtx(Mtx34* m){pose=*m;}} model;
void J3DModel_setBaseTRMtx(Model* m,Mtx34* src){m->setBaseTRMtx(src);}
cXyz wind;
cXyz* dKyw_get_wind_vec(){return &wind;}
int dKyw_get_wind_power(){return 0;}
void dComIfGp_get(){}
fopAc_ac_c* slotZero=&player;
fopAc_ac_c* linkActor=&player;
fopAc_ac_c* dComIfGp_getLinkPlayer(){return linkActor;}
fopAc_ac_c* dComIfGp_getPlayer(int){return slotZero;}
int sounds=0,sets=0;
int dComIfGp_getReverb(int){return 0;}
void mDoAud_seStart(int,cXyz*,int,int){++sounds;}
void klft_seStartCurrent(void*,int,int){++sounds;}
void def_se_set(void*,int,int){}
struct Shape {
    struct {cXyz mCenter;} mCyl;
    struct { float mRadius=250; cXyz mCenter; void SetC(cXyz* p){mCenter=*p;} } mSph;
    struct Params { unsigned mSPrm; } mObjTg{3}, mObjAt{0xb};
    unsigned mTgType=0x200000, mAtType=0x200000;
    u32 submitted=0;
    bool hit=false;
    bool ChkTgHit(){return hit;}
    void* GetTgHitObj(){return this;}
    void SetC(cXyz* c){mCyl.mCenter=mSph.mCenter=*c;}
    void Move(){}
};
void dComIfG_Ccsp_Set(Shape* s){s->submitted=stamp;++sets;}
void def_se_set(void*,void*,int){}
struct mDoExt_McaMorf { Model* mpModel=&model; } anchor;
struct KlftLine {u8 mpSize[20];cXyz mpPos[20];};
KlftLine* klftLine(KlftLine* l){return l;}
struct Globals {cXyz* mpWind;int mWindAngle,mWindPower;} globals;
Globals& klftGlobals(){return globals;}
struct klft_class:fopAc_ac_c {
    dBgW* mpBgW;
    Model* mpModel=&model;
    mDoExt_McaMorf* mpMorf[2]{&anchor,&anchor};
    Mtx34 mBgMtx;
    KlftLine mLineMat;
    cXyz mHimoTop[2],mRotTarget,mRotAmplitude,mSway,mSwayTarget,mSwayAmplitude,mCenter,mPathDir,mPathP0,mPathP1;
    csXyz mShakeAngle;
    s16 mTilt,mTiltDir,mWheelRot,mAnchorRotY,mRideTimer,mCounter,mHitTimer;
    float mWheelSe,mSpeed,mSpeedTarget,mPos,mSink,mSinkTarget;
    Shape mStts,mSph,mWindSph[2],mCoCyl[2];
};
fork60::rope::Rides klftRides;
fork60::liftwind::Gust klftGusts[3]{};
fork60::liftwind::Contact klftContacts[256]{};
namespace fork60::liftwind {
extern "C" void wwhd_fork_lift_gust(unsigned n,const Gust* g){klftGusts[n]=*g;}
}
#include "wood.inc"
struct GXColor {};
struct MflftParticleFrame {csXyz sp18;cXyz sp48;};
struct MflftEmitterView {float mRate,mSpread,mVolumeSweep;int mMaxFrame;cXyz mGlobalParticleScale;};
using JPABaseEmitter=MflftEmitterView;
struct mflft_class:fopAc_ac_c {
    struct {GXColor mColorK0;} tevStr;
    struct {
        cXyz pos[6][10];u8 size[6][10];
        cXyz* getPos(int i){return pos[i];}
        u8* getSize(int i){return size[i];}
    } mLineMat;
    int mType=1;
    void setLiftUp(cXyz*);
    s8 mRopeHp[3]{3,3,3};
    Shape mCyls[3];
    dBgW* pm_bgw;
    Model* mpModel=&model;
    Mtx34 mBgMtx;
    cXyz mRopeLiftPos[3],mRopeTopPos[3],mSwayOffset;
    csXyz mWobbleAngle;
    s16 mFrameCounter,mTiltAngleY,mTiltX,mMode,mLiftUpTimer,mRopeTopInitTimer,mRopeHitTimer[3];
    s8 mRopeCut[3],mCutCountTimer,mMagmaEffState;
    int mSwitchNo;
    float mWobbleAmpX,mWobbleAmpZ,mSwayX,mSwayZ,mLiftUpRate,mFallGroundY;
};
s16 himo_off_ya[8]={1,0,21845,10922,-21846,-10923,-32768,1};
int himo_off_check[3]={1,2,4};
float xd[3]{0,-117,117},zd[3]{-134,70,70};
cXyz* wind_vec;
int wy,wp;
int mflftWindPower(){return 0;}
struct dBgS_GndChk{cXyz m_pos;bool lava=false;};
void yogan_ct(dBgS_GndChk* g){g->lava=true;}
void dBgS_GndChk_dt(void*){}
void fcopy(float* d,float* a){*d=*a;}
int dComIfG_Bgsp(){return 0;}
float lavaY=10;
int lavaQueries=0;
cXyz lavaOrigin;
float cBgS_GroundCross(int,dBgS_GndChk* g){
    CHECK(g->lava);
    ++lavaQueries;
    lavaOrigin=g->m_pos;
    return lavaY;
}
int fopAcM_GetRoomNo(void*){return 0;}
int events=0,shocks=0,splashes=0,ropes=0;
struct RopeSave {
    int value=0, writes=0, breaks=0;
    bool wrongKey=false;
} ropeSave;
int dComIfGs_getEvent(){return 0;}
void dSv_event_onEventBit(int,int bit){
    ++events;
    if(bit==0x2A10)++ropeSave.breaks;
}
int dSv_event_getEventReg(int,int key){
    ropeSave.wrongKey |= key!=0xA507;
    return key==0xA507 ? ropeSave.value : 0;
}
void dSv_event_setEventReg(int,int key,int value){
    ++events;
    ++ropeSave.writes;
    ropeSave.wrongKey |= key!=0xA507;
    if(key==0xA507)ropeSave.value=value;
}
int lastSwitch;
void dComIfGs_onSwitch(int sw,int){lastSwitch=sw;++events;}
namespace dPa_name{constexpr int ID_AK_SN_MAGMALIFTSPLASH00=1,ID_AK_JN_OK=2,ID_AK_JN_ELEMENTKIKUZU00=3;}
constexpr int JA_SE_OBJ_BAL_LIFT_LANDING=1;
int chips=0;
void dComIfGp_particle_set(int id,void*,void*){if(id==1)++splashes;else ++chips;}
JPABaseEmitter* dComIfGp_particle_set(int id,void*,void*,void*,int,void*,int,GXColor*,GXColor*,void*){
    CHECK(id==3);return nullptr;
}
struct dVibration_c{};
dVibration_c* dComIfGp_getVibration(){return nullptr;}
void mflftShock(void*,int,int,void*){++shocks;}
void eff_cont(void*){}
using dCcD_Cyl=Shape;
using dCcD_GObjInf=Shape;
struct CcAtInfo { Shape* mpObj; u8 mDamage; fopAc_ac_c* mpActor; };
int ropePower=1, strikes=0;
void mflftAttackPower(CcAtInfo* c){c->mDamage=ropePower;c->mpActor=&player;++strikes;}
enum { JA_SE_LK_CUT_SBRIDGE_ROPE=1,JA_SE_LK_HIT_SBRIDGE_ROPE };
fork60::rope::Rides mflftRides;
fork60::rope::Support mflftSupport[256]{};
fork60::rope::Window mflftWindow[256][3]{};
#include "liftup.inc"
extern "C" void wwhd_fork_lift_flame(fopAc_ac_c*);
namespace fire {
float bure_p[12]{};
void himo_cut_control(mflft_class*,cXyz*,u8*,int){++ropes;}
#include "fire.inc"
}
struct IliftQuat {float angle=0,x=0,y=0,z=0,w=1;};
void quatCopy(IliftQuat* d,IliftQuat* s){*d=*s;}
struct IliftPoint {cXyz m_position;};
struct IliftPath {u8 m_closed;int m_num;IliftPoint m_points[3];};
IliftPath icePath{};
struct dBgS_Acch {u32 m_flags=~0u;enum {ROOF_NONE=1,WATER_NONE=2};};
IliftQuat c_identityQuat{};
struct daIlift_c {
    u32 mParameters=0,mpModel=0,cullMtx=0,mpBgW=0;
    int mAcchCir=0;
    float cullSizeFar=0,gravity=0;
    dBgS_Acch mAcch;
    Place old;
    cXyz speed;
    void CreateInit();
    u32 mFrameCount=0;
    BOOL _execute();
    void path_move();
    u32 mBsPcId=700, mSwitchIndex=0xff;
    Place home;
    u8 mRiderPresent=0,mRiderPrevious=0;
    cXyz mPreviousPlayerPosition;
    float mBgMtx[12]{},mWaveDecay=0;
    cXyz mRiderOffset;
    cXyz mTargetPoint,mPreviousPoint;
    Place current;
    float mMoveSpeed,mTargetSpeed,mRiderRadius;
    u16 mMoveTimer;
    s16 mWaveAngle,mWaveTarget;
    u8 mMoveState,mPathIndex;
    s8 mPointIndex,mPointDirection;
    int mWaveTime;
    IliftQuat mCurrentQuat,mTargetQuat;
    IliftPath* mpPath;
    enum {NEXT_POINT,ACCELERATE,CRUISE,DECELERATE};
    void set_next_pnt();
    void lift_normal_move();
    void set_mtx();
    void lift_wave();
};
cXyz iceMesh;
int iceMoves;
float iceAngle,iceZ;
void daIlift_c::set_mtx(){iceMesh=current.pos;iceAngle=mCurrentQuat.angle;iceZ=mCurrentQuat.z;}
namespace ilift_call {
void setCullBox(daIlift_c*,float,float,float,float,float,float){}
void setWall(int*,float,float){}
void setAcch(dBgS_Acch*,cXyz*,cXyz*,daIlift_c*,int,int*,cXyz*,int,int){}
u32 getRoomPath(u32 id,int room){CHECK(id==4 && room==3);return gabi::ea(&icePath);}
void registerBgW(u32,u32 mesh,daIlift_c* a){CHECK(mesh && mesh==a->mpBgW);}
int codes[2], writes=0, on=0;
int isSwitch(u32,u32 id,int room){CHECK(id==5&&room==3);return on;}
void changeAttributeCode(u32,int group,int code){codes[group-64]=code;++writes;}
void vectorCross(cXyz* p,cXyz* d,cXyz*){d->set(-p->z,0,p->x);}
void addCalcAngleS2(s16* p,s16 angle,int div,int max){cLib_addCalcAngleS2(p,angle,div,max);}
float addCalc(float* v,float target,float,float,float){*v+=std::clamp(target-*v,-1.f,1.f);return std::abs(target-*v);}
void vectorSubtract(cXyz* a,cXyz* d,cXyz* b){cXyz_mi(a,d,b);}
float vectorSquaredMag(cXyz* p){return p->x*p->x+p->y*p->y+p->z*p->z;}
bool vectorNormalizeRS(cXyz* p){float mag=std::sqrt(vectorSquaredMag(p));if(!mag)return false;cXyz_ml(p,p,1/mag);return true;}
void vectorNormalizeZP(cXyz* p,cXyz* d){*d=*p;vectorNormalizeRS(d);}
int vectorNotEqual(cXyz* p,cXyz*){return vectorSquaredMag(p)>0;}
void addCalcAngleS(s16* a,s16 target,int div,int max,int){*a+=std::clamp(s16(target-*a)/div,-max,max);}
u32 getPlay(){return 1;}
float sqrtf(float x){return std::sqrt(x);}
void addCalcPosXZ(cXyz* p,cXyz* target,float,float speed){
    cXyz d;cXyz_mi(target,&d,p);
    float len=std::sqrt(vectorSquaredMag(&d));
    if(len>speed)cXyz_ml(&d,&d,speed/len);
    cXyz_pl(p,p,&d);
}
void quaternionLerp(IliftQuat* a,IliftQuat* b,IliftQuat* d,float k){d->angle=a->angle+(b->angle-a->angle)*k;d->z=a->z+(b->z-a->z)*k;}
void moveBgW(u32){++iceMoves;}
}
fork60::rope::Rides iceRides;
u32 l_save=0;
constexpr int IliftPlayerProcess=168;
int fopAcM_GetName(fopAc_ac_c* a){return a==&player?168:99;}
float sine(u16 a){return cM_ssin(a);}
float cosine(u16 a){return cM_ssin(a+16384);}
struct dComIfG_inf_c {
    struct {struct {struct {fopAc_ac_c* get(){return slotZero;}} mpPlayer;} mPlayerInfo[1];} play;
} game;
dBgW iceBg;
namespace gabi {
template<class T>T* at(u32){return &game;}
template<> dBgW* at<dBgW>(u32 addr){CHECK(addr==gabi::ea(&iceBg));return &iceBg;}
template<> IliftPath* at<IliftPath>(u32 addr){CHECK(addr==gabi::ea(&icePath));return &icePath;}
}
namespace t60objw {bool fsPos(u32,cXyz*){return false;}}
cXyz c_zero;
cXyz* vec(u32 address){
    CHECK(address==gabi::ea(&player)+0x314);
    return &player.current.pos;
}
#include "ice.inc"

// Independent calculations in double, with a float ULP bound on the
// intermediate multiply, add, and table lookup in the path projection.
void near(float value,double ref) {
    float rounded=float(ref);
    float ulp=std::nextafter(rounded,INFINITY)-rounded;
    if (!(std::abs(value-ref)<=4*ulp)) {
        std::fprintf(stderr,"got %.10g expected %.10g ulp %.10g\n",value,ref,ulp);
        std::exit(1);
    }
}
void phase(bool closing){CHECK(dt==.5f && !swaps);tick=closing;++stamp;}
// Exercise the real saved-transform substitution independently of the
// shared profile admission. A rider can skip a Move or board between moves.
void carry(dBgW& b,float start){
    using Motion=fork60::passengers::Motion;
    struct Mesh {Mtx34 mCurMtx,mOldMtx;s16 m_diff_shape_angle_y;} bg{b.mesh,b.old,0};
    for(int from=0;from<3;++from){
        Motion::Sample saved{};
        const float origin=from==0?start:from==1?b.old.m[0][3]:b.mesh.m[0][3];
        saved.matrix[0][3]=origin;
        if(from==2)
            for(int i=0;i<3;++i)for(int j=0;j<4;++j)saved.matrix[i][j]=b.mesh.m[i][j];
        float foot=origin+17;
        int calls=0;
        Motion::correct(saved,&bg,[&]{
            ++calls;
            foot=foot-bg.mOldMtx.m[0][3]+bg.mCurMtx.m[0][3];
        });
        CHECK(calls==(from!=2));
        near(foot,217.1);
        CHECK(bg.mOldMtx.m[0][3]==b.old.m[0][3]);
    }
}
void admission(){
    struct Mesh {
        u32 pm_base=1,m_flags=1,m_crr_func=0x024EE658,m_id=7;
        Mtx34 mCurMtx{};
    } bg;
    wwhd_t60_exec_proc=0x2000;
    for(int profile:{0x5b,0x5c,0x5d}){
        gabi::profile=profile;
        fork60::passengers::Motion motion{};
        bg.m_crr_func=profile==0x5d?0x024EE708:0x024EE658;
        phase(false);
        motion.probe(100,0x2314);
        CHECK(motion.board(0x1000,4,&bg,0x2000,100));
        phase(true);
        CHECK(motion.previous(0x1000,4,gabi::ea(&bg),7,100,0x2314));
        CHECK(!motion.previous(0x1000,5,gabi::ea(&bg),7,100,0x2314));
        motion.reset(7);
        CHECK(!motion.previous(0x1000,4,gabi::ea(&bg),7,100,0x2314));
        bg.m_crr_func=0;
        CHECK(!motion.rigid(0x1000,&bg));
    }
}
void wood(){
    klft_class a{};
    dBgW b{}; b.base=&a.mBgMtx; a.mpBgW=&b;
    a.mPathDir={1000,0,0};
    a.mPos=20;a.mSpeedTarget=.5f;a.mHitTimer=41;
    sets=sounds=0;
    phase(false); daKlft_Execute(&a);
    CHECK(b.moves==1 && sets==0 && a.mHitTimer==41 && a.mCounter==0 && !sounds);
    // Acceleration of .01 path units/tick, speed before displacement.
    near(b.mesh.m[0][3],200.0375);
    CHECK(std::abs(b.mesh.m[0][3]-200.05f)>.01f); // reject chord
    near(a.mCenter.x,200.0375);
    const int index=int(20.00375*32768/100)&~7;
    near(b.mesh.m[1][3],-100-100*std::sin(index*pi/32768));
    phase(true); daKlft_Execute(&a);
    CHECK(b.moves==2 && a.mHitTimer==40 && sounds==1 && sets==5 && a.mCounter==1);
    near(a.mSpeed,.01);near(a.mPos,20.01);near(b.mesh.m[0][3],200.1);
    // A translated rider boarding at mid must inherit only the remainder.
    near(b.old.m[0][3],200.0375);
    carry(b,200);
    for(int i=0;i<120;++i){
        const float p=a.mPos,v=a.mSpeed;
        const double dv=std::clamp(double(a.mSpeedTarget)-v,-.01,.01);
        phase(false); daKlft_Execute(&a);
        near(b.mesh.m[0][3],std::min(80.,p+v/2.+dv*3/8)*10);
        phase(true); daKlft_Execute(&a);
        near(a.mPos,std::min(80.,p+v+dv));
    }
    a.mPos=79.875f;a.mSpeed=.5f;
    phase(false);daKlft_Execute(&a);near(b.mesh.m[0][3],800);
    phase(true);daKlft_Execute(&a);CHECK(a.mSpeed==0 && a.mPos==80);
    const int before=b.moves;
    phase(false);mode=2;daKlft_Execute(&a);mode=0;daKlft_Execute(&a);mode=1;
    passengers=1;daKlft_Execute(&a);passengers=2;daKlft_Execute(&a);passengers=0;
    a.mSph.hit=true;daKlft_Execute(&a);
    CHECK(b.moves==before+1);
    a.mSph.hit=false;
    for(int sign:{-1,1}){
        a.mPos=50;a.mSpeed=0;a.mHitTimer=0;
        a.mWindSph[sign>0].hit=true;
        phase(false);daKlft_Execute(&a);
        near(b.mesh.m[0][3],500+.375*sign);
        CHECK(!a.mHitTimer);
        phase(true);daKlft_Execute(&a);
        CHECK(a.mHitTimer==60);
        near(b.mesh.m[0][3],500+sign);
        a.mWindSph[sign>0].hit=false;
    }
}
void flame(){
    mflft_class a{}; dBgW b{}; b.base=&a.mBgMtx;a.pm_bgw=&b;
    a.mSwayX=10;a.mWobbleAmpX=1000;a.mCutCountTimer=2;
    a.mRopeCut[0]=1;
    phase(false);fire::daMflft_Execute(&a);
    CHECK(b.moves==1 && a.mFrameCounter==0 && a.mCutCountTimer==2 && ropes==0);
    near(b.mesh.m[0][3],10*std::sin(368*pi/32768));
    CHECK(b.mesh.m[0][0]==-1536+int(1000*std::sin(744*pi/32768)));
    phase(true);fire::daMflft_Execute(&a);
    CHECK(a.mTiltX==-3072 && a.mFrameCounter==1 && a.mCutCountTimer==1 && ropes==2);
    phase(false);fire::daMflft_Execute(&a);
    near(b.mesh.m[0][3],9.875*std::sin(1120*pi/32768));
    phase(true);fire::daMflft_Execute(&a);
    CHECK(events==1);
    a.mRopeCut[1]=a.mRopeCut[2]=1;
    phase(false);fire::daMflft_Execute(&a);CHECK(events==1 && !a.mMode);
    phase(true);fire::daMflft_Execute(&a);CHECK(events==3 && a.mMode==1);
    a.current.pos.y=a.mBgMtx.m[1][3]=1000;
    a.speed.y=-10;
    for(int i=0;i<23;++i){
        auto y=[](double t){return std::max(90.,1000-10*t-2.5*t*(t-1));};
        phase(false);fire::daMflft_Execute(&a);
        near(b.mesh.m[1][3],y(i+.5));
        phase(true);fire::daMflft_Execute(&a);
        near(b.mesh.m[1][3],y(i+1));
        CHECK(a.speed.y==(y(i+1)==90?0:-15-5*i));
    }
    CHECK(events==3 && shocks==1 && splashes==1);
    CHECK(fork60::rope::fall(500,-300,90)==350);
    a.mLiftUpTimer=5;a.current.pos.y=200;
    phase(false);fire::daMflft_Execute(&a);
    CHECK(b.mesh.m[1][3]==145 && b.mesh.m[1][1]==5 && a.mLiftUpTimer==5);
    phase(true);fire::daMflft_Execute(&a);
    CHECK(b.mesh.m[1][3]==200 && a.mLiftUpTimer==4 && shocks==1);
    int moves=b.moves;
    phase(false);fire::daMflft_Execute(&a);
    CHECK(b.moves==moves+1);
    near(b.mesh.m[1][3],198.125); // Released, move before gravity.
    phase(true);a.speed.y=0;a.mLiftUpTimer=5;fire::daMflft_Execute(&a);
    a.speed.y=0;a.mLiftUpTimer=5;
    phase(false);fire::daMflft_Execute(&a);
    CHECK(b.mesh.m[1][3]==200);
}
void riders(bool later){
    for(int contact=0;contact<5;contact++){
        klft_class a{}; dBgW b{}; b.base=&a.mBgMtx;a.mpBgW=&b;
        a.mBsPcId=100+10*later+contact;
        a.mPos=50;a.mPathDir.x=1000;a.mCenter.x=500;
        auto ride=[&]{
            // Sample the boundary at local X=100 and step out to X=120.
            float x=contact==0?101.f:contact==2&&!tick?100.f:contact==2?120.f:80.f;
            if(contact==3&&!tick)x=120.f;
            if(x>100)return;
            player.current.pos.set(a.mCenter.x+x,0,a.mCenter.z);player.old.pos=player.current.pos;
            ride_call_back(&b,&a,&player);
            ride_call_back(&b,&a,&player);
        };
        for(int j=0;j<2;++j){
            phase(j==1);
            if(!later)ride();
            daKlft_Execute(&a);
            if(later)ride();
            if(contact==4 && !j) ++a.mBsPcId;
        }
        phase(false);daKlft_Execute(&a);
        if(!contact) CHECK(!a.mRideTimer && !a.mTilt && !a.mSink);
        else if(contact==2) {
            CHECK(a.mRideTimer && a.mTilt==(later?150:135));
            if(!later)near(a.mSink,-2.5);
        } else if(contact>=3) CHECK(a.mTilt==(later?120:108) && a.mRideTimer);
        else CHECK(a.mTilt==(later?240:216) && a.mRideTimer);
    }
    mflft_class m{};dBgW b{};b.base=&m.mBgMtx;m.pm_bgw=&b;
    m.mBsPcId=300+later;
    phase(false);if(later)fire::daMflft_Execute(&m);
    player.current.pos.set(20,0,10);player.old.pos.set(16,0,10);
    fire::ride_call_back(&b,&m,&player);
    if(!later)fire::daMflft_Execute(&m);
    phase(true);fire::daMflft_Execute(&m);
    phase(false);fire::daMflft_Execute(&m);
    CHECK(m.current.angle.z==(later?-10:-9));
    near(m.mSwayX,later?.6:.35);
}
void reuse(){
    bool brief=true;
    fork60::rope::Rides ledger{};
    klft_class a{};
    dBgW b{};
    const fork60::rope::Load load{0,0,100,0,0,true,false};
    phase(false);CHECK(!ledger.report(&a,&b,2,load,brief));
    ++a.mBsPcId;phase(true);ledger.consume(&a,&b,klftLoad);
    CHECK(!a.mTilt);
    phase(false);CHECK(!ledger.report(&a,&b,2,load,brief));
    phase(true);ledger.consume(&a,&b,klftLoad);
    CHECK(a.mTilt==150);
    CHECK(!ledger.report(&a,&b,2,load,brief)); // Changed actor order.
    phase(false);phase(true);ledger.consume(&a,&b,klftLoad);
    CHECK(a.mTilt==150);
    phase(false);CHECK(!ledger.report(&a,&b,2,load,brief));
    phase(true);ledger.consume(&a,&b,klftLoad);
    CHECK(a.mTilt==292); // New board after release.
}
void ice(){
    daIlift_c a{};IliftPath p{};p.m_num=3;
    p.m_points[1].m_position={60,80,0};
    a.mpPath=&p;a.mPointDirection=1;a.mTargetQuat.angle=80;
    a.mTargetSpeed=4;
    for(int i=0;i<4;++i){
        phase(false);iceHalf(&a);
        double t=i+.5,dist=t*(t+1)/2;
        near(iceMesh.x,.6*dist);near(iceMesh.y,.8*dist);
        CHECK(iceAngle==10 && !a.mWaveAngle && !a.mWaveTime && a.mMoveSpeed==i);
        CHECK(a.mPointIndex==(i?1:0) && a.mMoveTimer==i);
        a.lift_normal_move();
        near(a.current.pos.x,.3*(i+1)*(i+2));near(a.current.pos.y,.4*(i+1)*(i+2));
    }
    a.mMoveState=daIlift_c::DECELERATE;
    iceHalf(&a);near(iceMesh.x,6+.6*1.625);
    a.current.pos={59.7f,79.6f,0};
    iceHalf(&a);CHECK(iceMesh.x==60 && iceMesh.y==80 && iceMoves==6);
    // CreateInit seeds point 1, direction +1 and both targets at point
    // 1. NEXT_POINT advances to 2 before the first acceleration.
    daIlift_c initialized{};auto& r=initialized;
    r.mpPath=&p;r.mPointDirection=1;r.mPointIndex=1;
    r.mTargetPoint=r.mPreviousPoint=p.m_points[1].m_position;
    p.m_points[2].m_position={0,0,100};r.mTargetSpeed=4;
    r.mSwitchIndex=5;r.home.roomNo=3;
    phase(false);iceHalf(&r);
    near(iceMesh.z,.375);CHECK(!iceMesh.x && r.mPointIndex==1 && r.mPointDirection==1);
    CHECK(ilift_call::codes[0]==21 && ilift_call::codes[1]==9);
    phase(true);ilift_call::on=1;iceAttributes(&r);r.lift_normal_move();
    CHECK(ilift_call::codes[0]==15 && ilift_call::codes[1]==0 && ilift_call::writes==4);
    CHECK(r.mPointIndex==2 && r.current.pos.z==1);
    for(int n=0;n<40 && r.mMoveState!=daIlift_c::NEXT_POINT;++n)r.lift_normal_move();
    CHECK(r.mMoveState==daIlift_c::NEXT_POINT);
    phase(false);iceHalf(&r);CHECK(iceMesh.x>0 && r.mPointDirection==1 && r.mPointIndex==2);
    phase(true);r.lift_normal_move();CHECK(r.mPointDirection==-1 && r.mPointIndex==1);
    // Earlier Link at an edge. The sampled wave must not consume a
    // second load, reset the live wave clock or mutate a saved offset.
    r.mPathIndex=0xff;r.mWaveTime=13;r.mBgMtx[3]=100;
    dBgW bg{};player.current.pos={180,0,0};r.mRiderOffset={7,0,0};
    phase(false);rideCallBack(&bg,&r,&player);
    auto* load=iceRides.playerAtMidpoint(&r,&bg);
    CHECK(load && load->x==80);
    dt=1;iceHalf(&r,load);dt=.5f;
    CHECK(iceZ<0);
    CHECK(r.mWaveTime==13 && !r.mRiderPresent && !r.mWaveAngle && r.mRiderOffset.x==7);
    phase(true);rideCallBack(&bg,&r,&player);rideCallBack(&bg,&r,&player);
    iceRides.consume(&r,&bg,iceLoad);
    CHECK(r.mWaveAngle==-40 && r.mRiderRadius==80 && !r.mWaveTime && r.mRiderPresent);
    r.mRiderPresent=0;
    phase(false);rideCallBack(&bg,&r,&player);
    phase(true);iceRides.consume(&r,&bg,iceLoad);
    CHECK(r.mWaveAngle==-57 && r.mRiderPresent);
    r.mRiderPresent=0;fopAc_ac_c crate{};
    r.mPreviousPlayerPosition=player.current.pos;
    r.mRiderPrevious=1;r.mWaveTime=1;
    player.current.pos.x+=9;slotZero=&crate;
    phase(false);iceHalf(&r);CHECK(r.mRiderRadius==80 && r.mWaveTime==1);
    phase(true);r.lift_wave();
    CHECK(r.mWaveTarget==-1600 && !r.mRiderRadius);
    mode=0;CHECK(icePlayer(1)==gabi::ea(&crate));mode=1;slotZero=&player;
    const s16 released=r.mWaveAngle;
    phase(false);rideCallBack(&bg,&r,&crate);
    CHECK(!iceRides.playerAtMidpoint(&r,&bg));
    phase(true);iceRides.consume(&r,&bg,iceLoad);
    CHECK(!r.mRiderPresent && r.mWaveAngle==released);
}
void iceControls(){
    icePath.m_num=3;
    icePath.m_points[1].m_position={120,0,0};
    icePath.m_points[2].m_position={0,0,100};
    unsigned serial=9000;
    auto create=[&](daIlift_c& a,unsigned path){
        a.mBsPcId=++serial;a.mpBgW=gabi::ea(&iceBg);
        a.mParameters=(5<<12)|(path<<4);a.current.roomNo=a.home.roomNo=3;
        a.CreateInit();
        CHECK(a.mSwitchIndex==5 && a.mPathIndex==path && a.gravity==-5);
    };
    for(int closed:{0,1}){
        icePath.m_closed=closed;
        daIlift_c a{};create(a,4);
        CHECK(a.mPointIndex==1 && a.mPointDirection==1 && a.mTargetPoint.x==120);
        phase(false);a._execute();
        CHECK(!a.mFrameCount && a.mPointIndex==1);near(iceMesh.z,.375);
        phase(true);a._execute();CHECK(a.mFrameCount==1 && a.mPointIndex==2 && iceMesh.z==1);
        for(int i=0;i<40 && a.mMoveState!=a.NEXT_POINT;i++){
            phase(false);a._execute();phase(true);a._execute();
        }
        CHECK(a.mMoveState==a.NEXT_POINT && a.mPointIndex==2);
        const u32 frames=a.mFrameCount;
        phase(false);a._execute();CHECK(a.mPointIndex==2 && a.mFrameCount==frames);
        phase(true);a._execute();CHECK(a.mPointIndex==(closed?0:1) && a.mPointDirection==(closed?1:-1));
    }
    for(float distance:{49.5f,50.f,50.5f}){
        daIlift_c a{};create(a,4);
        a.mMoveState=a.CRUISE;a.mMoveSpeed=4;a.current.pos.x=120-distance;
        phase(false);a._execute();near(iceMesh.x,122-distance);CHECK(a.mMoveState==a.CRUISE);
        phase(true);a._execute();near(iceMesh.x,124-distance);
        CHECK(a.mMoveState==(distance<50?a.DECELERATE:a.CRUISE));
    }
    for(bool before:{false,true})for(float z:{0.f,75.f})for(int contact:{0,1,2,3}){
        daIlift_c a{};create(a,0xff);
        fopAc_ac_c crate{};crate.mBsPcId=107;crate.current.pos={0,0,z};
        player.current.pos={80,0,0};
        for(int j=0;j<2;j++){
            phase(j);ilift_call::on=j;
            if(before)rideCallBack(&iceBg,&a,&crate);
            if(contact&(1<<j))rideCallBack(&iceBg,&a,&player);
            if(!before)rideCallBack(&iceBg,&a,&crate);
            a._execute();
            CHECK(ilift_call::codes[0]==(j?15:21) && ilift_call::codes[1]==(j?0:9));
        }
        CHECK(a.mWaveAngle==(contact==3?-40:contact?-20:0));
        CHECK(a.mRiderOffset.x==(contact?80:0) && a.mRiderOffset.z==0);
        // The controlled actor changes during a nine-unit Link release.
        // A centered crate must not zero the axis. A +Z crate must not rotate it.
        slotZero=&crate;player.current.pos.x+=9;
        phase(false);rideCallBack(&iceBg,&a,&crate);a._execute();
        phase(true);a._execute();slotZero=&player;
        CHECK(a.mWaveTarget==(contact?-1600:0) && a.mTargetQuat.x==0 && !a.mRiderRadius);
        CHECK((a.mTargetQuat.z<0)==bool(contact));
    }
}
void damage(bool middle){
    mflft_class a{};dBgW b{};b.base=&a.mBgMtx;a.pm_bgw=&b;
    a.mBsPcId=1001+middle;a.mSwitchNo=6;a.mRopeTopInitTimer=10;
    a.current.pos.y=a.home.pos.y=500;
    int startEvents=events,previous=strikes;
    // Creation followed by real midpoint and closing submissions. A
    // collision Move clears only cylinders actually present this step.
    phase(true);fire::daMflft_Execute(&a);
    auto sample=[&](bool close,int index,int damage){
        phase(close);fire::daMflft_Execute(&a);
        bool live=false;
        for(int i=0;i<3;++i){
            auto& c=a.mCyls[i];
            if(c.submitted!=stamp)continue;
            c.hit=i==index;
            if(c.hit){live=true;ropePower=damage;}
        }
        return live;
    };
    for(int i=0;i<3;++i){
        if(!middle)sample(false,-1,0);
        CHECK(sample(!middle,i,1));
        if(middle){
            CHECK(fork60::rope::submitted(gabi::ea(&a),a.mBsPcId,0x478+i*0x130));
            if(i) CHECK(!fork60::rope::submitted(gabi::ea(&a),a.mBsPcId,0x478));
        }
        CHECK(!fork60::rope::registered(gabi::ea(&a),a.mBsPcId+1));
        if(!middle){
            CHECK(!sample(false,i,2));
            CHECK(a.mRopeHp[i]==2 && strikes==previous+1);
        }
        sample(true,-1,0);
        CHECK(a.mRopeHp[i]==2 && a.mRopeHitTimer[i]==15 && strikes==++previous);
        // Attack every phase up to the first eligible instant. A strong
        // hit converts to four damage, once, six native intervals later.
        for(int j=0;j<5;++j){
            sample(false,i,2);sample(true,i,2);
            CHECK(a.mRopeHp[i]==2 && strikes==previous);
        }
        CHECK(sample(false,i,2)==middle);
        CHECK(!sample(true,i,2)); // A second attacker cannot hit the severed cylinder.
        CHECK(a.mRopeHp[i]==-2 && a.mRopeCut[i] && strikes==++previous);
        CHECK(a.mMode==(i==2) && events==startEvents+(i==2?2:0));
        CHECK(a.mCutCountTimer==20 && chips==strikes);
    }
    for(int j=0;j<3;++j){sample(false,2,2);sample(true,2,2);}
    CHECK(a.mMode==1 && events==startEvents+2 && strikes==previous);
}
// Link queries lava separately from his supporting polygon. Model the
// horizontal magma plane and feed the carried foot to his real decision.
namespace lavaProbe {
using f64=double;
constexpr int FALSE=0, LK_demoType=0;
struct cBgS_PolyInfo {};
struct Query:cBgS_PolyInfo { cXyz m_pos; };
struct Checks { Query mLavaGndChk; } checks;
Checks& linkMotionQueries(u32){return checks;}
Query& linkMotionGroundCheck(Query& q){return q;}
bool LK_callB(u32){return false;} // main room, outside the boss arena
namespace LinkActionApi {
double groundCross(int,Query& q){
    CHECK(q.m_pos.x==1150 && q.m_pos.z==-750);
    return q.m_pos.y>=lavaY ? lavaY : -1.e9;
}
}
namespace LinkMotionApi {int getAttributeCode(int,u32){return 6;}}
struct daPy_lk_c {
    Place current;
    Query mLavaGndChk;
    float m35D4;
    struct {float m_ground_h;} mAcch;
    int damage=0;
    BOOL checkLavaFace(cXyz*,int);
    int procLavaDamage_init(){CHECK(false);return 0;}
    int dProcLavaDamage_init(){return ++damage;}
    void startRestartRoom(int,int,float,int){CHECK(false);}
};
#include "lava.inc"
void check(float before,float foot,float floor){
    daPy_lk_c a{};
    cXyz old{1150,before,-750};
    a.current.pos={1150,foot,-750};
    a.mAcch.m_ground_h=floor;
    hybridCheck("rope-damage",!a.checkLavaFace(&old,0) && !a.damage,
                "supported old=%g foot=%g floor=%g",before,foot,floor);
    // Lose support and cross the same plane. Equality alone is harmless.
    a.mAcch.m_ground_h=-1.e9f;
    a.current.pos.y=lavaY;
    CHECK(!a.checkLavaFace(&old,0) && !a.damage);
    a.current.pos.y=lavaY-1;
    hybridCheck("rope-damage",a.checkLavaFace(&old,0) && a.damage==1 && a.current.pos.y==lavaY,
                "unsupported old=%g floor=%g",before,floor);
}
}
namespace geyser {
using FlamePlatformView=mflft_class;
enum { MODE_WAIT,MODE_WAIT2,MODE_L_BEFORE,MODE_L_U,MODE_U,MODE_U_L,fpcNm_MFLFT_e=0x5b };
namespace daObjFlame {
struct Act_c:fopAc_ac_c {
    int mType=1,mModeProc=MODE_L_U,mbEmPosUpdate=1,mbLiftingObj=0;
    float mTimer=22,mHeight=0,mHeightRatio=1,mExtraScaleY=1;
    cXyz mOrigScale{1,1,1};
    s16 mRotY=0;
    int clocks=0,switches=0;
    int mReverb=0,mEm0State=0;
    void mode_l_u();
    void mode_u();
    u32 mode_l_before();
    u32 se_fireblast_omen(){return 0;}
    void ki_make(){}
    int prm(int,int){return 0;}
    void eff_hase(){}
    void set_switch(){++switches;}
};
}
using daObjFlame::Act_c;
constexpr int JA_SE_FIREBLAST_BLOW=1;
u32 Flame_audio(int,void*,int,int){return 0;}
#include "flame_modes.inc"
struct FlameAttr {float mTimerStep=1,mVerticalScale=3.3333334922790527f,mModelScaleXZ=1,mModelScaleY=1;};
struct {FlameAttr mType[4];} l_attr;
struct {float mValue;} l_raiseFlag;
Act_c* active=nullptr;
int approval=1;
constexpr u32 fopAcStts_NOCULLEXEC_e=128,fopAcCnd_NODRAW_e=4;
int dComIfGp_getEvent(){return 0;}
mflft_class* deck=nullptr;
int liftup_magmarock(fopAc_ac_c*,Act_c*){return 0;}
void Flame_search(int(*cb)(fopAc_ac_c*,Act_c*),Act_c* f){if(deck)cb(deck,f);}
void Flame_setMtx(Act_c*){}
void Flame_modeProc(Act_c* a){
    ++a->clocks;
    a->mTimer-=l_attr.mType[a->mType].mTimerStep;
    if(a->mModeProc==MODE_L_BEFORE)a->mode_l_before();
    else if(a->mModeProc==MODE_L_U){
        a->mode_l_u();
        a->eyePos=a->current.pos;
        a->eyePos.y+=a->mHeight*1500.f*l_attr.mType[a->mType].mVerticalScale*a->mHeightRatio;
    }else if(a->mModeProc==MODE_U)a->mode_u();
}
struct {u32 mLift=1;} vt;
auto* Flame_liftVtable(void*){return &vt;}
bool Flame_isActor(void* p){return p;}
void Flame_addCalc(float*,float,float,float,float){}
void JUT_ASSERT_fail(const char*,int,const char*){CHECK(false);}
namespace mDoMtx_stack_c {
void push(){}
void pop(){}
Mtx34* get(){return &stack;}
void transM(float x,float y,float z){MtxTrans(x,y,z,1);}
}
cXyz l_origin;
void PSMTXTrans(Mtx34*,float x,float y,float z){MtxTrans(x,y,z,0);}
void mDoMtx_ZXYrotM(Mtx34*,int,int,int){}
void PSMTXMultVec(Mtx34*,cXyz* p,cXyz* v){MtxPosition(p,v);}
namespace gabi {
using ::gabi::Local; using ::gabi::fmadds;using ::gabi::ea;
template<class T>T load(u32 addr){CHECK(addr==0x101F3084);return 0;}
template<class T>T call(unsigned f,int,Act_c*){CHECK(f==0x02540158);return approval;}
template<class T>T call(unsigned f,unsigned filter,u32* id){
    CHECK(f==0x025D5218 && filter==0x025E1234);
    return active && active->mBsPcId==*id ? active : nullptr;
}
void call_ptr(unsigned,fopAc_ac_c* a,cXyz* p){static_cast<mflft_class*>(a)->setLiftUp(p);}
}
#include "flame.inc"
// M_NewD2 Room 2. Sample the last registered rope on either phase.
// Start the type-1 rise on the break itself or just after lava contact.
void room2(bool flameFirst,bool midpointHit,bool onBreak){
    static u32 process=9000;
    mflft_class a{}; dBgW bg{}; bg.base=&a.mBgMtx; a.pm_bgw=&bg;
    a.mBsPcId=++process;a.mSwitchNo=0x0a;a.mRopeCut[0]=a.mRopeCut[1]=1;
    a.current.pos=a.home.pos={1150,4200,-750};
    Act_c f{};f.mProcName=0x10b;f.mBsPcId=++process;
    f.current.pos=f.eyePos={1150,-800,-750};
    f.mModeProc=onBreak?MODE_L_BEFORE:MODE_WAIT;
    f.mTimer=onBreak?2:100;
    active=&f;deck=&a;lavaY=-800;lastSwitch=-1;
    const int queries=lavaQueries,breaks=ropeSave.breaks,splash=splashes,shock=shocks;
    const int priorEvents=events;
    // A Link executing after the lift requests a hold on a whole-frame
    // floor at close. Feed the resulting passenger state into the next pair.
    const u32 key=t60wc::keyWhole(::gabi::ea(&a));
    float foot=4200;
    using Motion=fork60::passengers::Motion;
    Motion::Sample ride{};
    for(int half=-2;half<=(onBreak?2:98);++half){
        phase(half%2==0);
        // Supply the scheduled warning. Its 23 countdowns use mode_l_before.
        if(!onBreak && half==47){f.mModeProc=MODE_L_BEFORE;f.mTimer=23;}
        if(flameFirst)Flame_Method_Execute(&f);
        fire::daMflft_Execute(&a);
        if(!flameFirst)Flame_Method_Execute(&f);
        auto& rope=a.mCyls[2];
        if(half==(midpointHit?-1:-2)){
            CHECK(rope.submitted==stamp);
            rope.hit=true;ropePower=2;
        }
        if(half<0)continue;
        CHECK(f.clocks==2+half/2 && f.switches==f.clocks);
        if(tick){
            passengers=wwhd_t60_latch_pending(key,a.mBsPcId)?fork60::passengers::PlayerHeld:0;
            hybridCheck("rope-support",!passengers,"whole-frame hold after release at half=%d",half);
        }
        CHECK(a.mMode==1 && rope.submitted!=stamp && lavaQueries==queries+1);
        CHECK(lavaOrigin.x==1150 && lavaOrigin.y==5200 && lavaOrigin.z==-750);
        CHECK(a.mFallGroundY==-800 && lastSwitch==10 && ropeSave.breaks==breaks+1 && events==priorEvents+2);
        const float y=bg.mesh.m[1][3];
        CHECK(y==model.pose.m[1][3] && y>=lavaY+80);
        CHECK(bg.mesh.m[0][3]==1150 && bg.mesh.m[2][3]==-750);
        // Controlled centre contact. Typical maps local (0,0,0) to the
        // deck origin even as the support changes its vertical scale.
        const float previousFoot=foot;
        if(half){
            struct Mesh {Mtx34 mCurMtx,mOldMtx;s16 m_diff_shape_angle_y;} mesh{bg.mesh,bg.old,0};
            Motion::correct(ride,&mesh,[&]{
                foot=mesh.mCurMtx.m[1][3]+(foot-mesh.mOldMtx.m[1][3])
                    /mesh.mOldMtx.m[1][1]*mesh.mCurMtx.m[1][1];
            });
            hybridCheck("rope-support",foot==y && foot>lavaY,"foot=%g deck=%g half=%d",foot,y,half);
        }
        lavaProbe::check(previousFoot,foot,y);
        std::memcpy(ride.matrix,bg.mesh.m,sizeof ride.matrix);
        player.old.pos=player.current.pos={1150,foot,-750};
        fire::ride_call_back(&bg,&a,&player);
        if(onBreak){
            // A flame before the break sees the 200-unit hanging gate.
            // A later flame sees the released deck and spends its zero-cap
            // command here, leaving 50 units of travel for the next tick.
            const float want=4200-(flameFirst?0:25*half);
            const int commands=(!flameFirst)+(half==2);
            const int timer=half==2?4:flameFirst?0:5;
            hybridCheck("rope-release",y==want && a.mLiftUpTimer==timer &&
                        a.mLiftUpRate==commands*.05f && shocks==shock+(commands!=0),
                        "flameFirst=%d midpointHit=%d half=%d y=%g expected=%g timer=%d rate=%g shocks=%d",
                        flameFirst,midpointHit,half,y,want,a.mLiftUpTimer,a.mLiftUpRate,shocks-shock);
        }else{
            // Move, then subtract 5. The first floor crossing is between
            // t=44.5 and 45. At t=46 the blast starts with zero chase cap.
            const double t=half*.5;
            const double fall=std::max(-720.,4200-2.5*t*(t-1));
            const int rise=std::max(0,half-92);
            const int n=rise/2;
            const double want=fall+25*(n+1)*(n+rise%2);
            const int impacts=half>=90,starts=half>=92;
            const double speed=rise>0?-5:impacts?0:-5*t; // floor clears gravity even on zero-cap support
            CHECK(bg.mesh.m[1][1]==(half>=91?5:1) && a.mLiftUpTimer==4*starts);
            CHECK(f.mModeProc==(starts?MODE_L_U:half>=47?MODE_L_BEFORE:MODE_WAIT));
            hybridCheck("rope-lava",y==want && splashes==splash+impacts &&
                        shocks==shock+impacts+starts && (!tick || a.speed.y==speed),
                        "flameFirst=%d midpointHit=%d t=%g y=%g expected=%g speed=%g",
                        flameFirst,midpointHit,t,y,want,a.speed.y);
        }
    }
    active=nullptr;deck=nullptr;lavaY=10;passengers=0;
}
void run(bool earlier){
    mflft_class a{}; dBgW b{}; b.base=&a.mBgMtx; a.pm_bgw=&b;
    a.mBsPcId=900+earlier;a.mMode=1;a.mFallGroundY=10;
    for(auto& cut:a.mRopeCut)cut=1;
    Act_c f{};f.mProcName=0x10b;f.mBsPcId=3000+earlier;active=&f;deck=&a;
    a.current.pos.y=a.mBgMtx.m[1][3]=90;
    int initial=shocks;
    for(int n=1;n<=25;++n){
        const float start=a.mBgMtx.m[1][3];
        const float y=a.current.pos.y,rate=a.mLiftUpRate;
        phase(false);
        auto preview=[&]{Flame_Method_Execute(&f);CHECK(f.clocks==n-1);};
        if(earlier)preview();
        fire::daMflft_Execute(&a);
        if(!earlier)preview();
        CHECK(a.current.pos.y==y && a.mLiftUpRate==rate);
        const float mid=b.mesh.m[1][3];
        phase(true);
        auto real=[&]{Flame_Method_Execute(&f);CHECK(f.clocks==n && f.switches==n);};
        if(earlier)real();
        fire::daMflft_Execute(&a);
        if(!earlier)real();
        near(mid,(start+b.mesh.m[1][3])*.5);
        near(a.mLiftUpRate,std::min(1.,n*.05));
        CHECK(a.mLiftUpTimer==4 && a.current.pos.y==b.mesh.m[1][3]);
        CHECK(shocks==initial+1);
    }
    f.mTimer=1;
    phase(false);CHECK(!previewLift(&f,liftPreview));
    const float y=a.current.pos.y;
    fire::daMflft_Execute(&a);
    near(b.mesh.m[1][3],y-1.875);
    f.mModeProc=MODE_L_BEFORE;CHECK(previewLift(&f,liftPreview));
    f.mTimer=2;CHECK(!previewLift(&f,liftPreview));
    f.mType=2;CHECK(!previewLift(&f,liftPreview));
    active=nullptr;deck=nullptr;
}
void cancellation(){
    for(int test=0;test<5;++test){
        mflft_class a{};dBgW bg{};a.pm_bgw=&bg;bg.base=&a.mBgMtx;
        a.mBsPcId=5400+test;a.mMode=1;a.current.pos.y=a.mBgMtx.m[1][3]=500;
        a.mLiftUpRate=.25f;a.speed.y=-10;a.mLiftUpTimer=1;
        Act_c f{};f.mBsPcId=4400+test;f.mProcName=0x10b;active=&f;deck=&a;
        phase(false);fire::daMflft_Execute(&a);Flame_Method_Execute(&f);
        CHECK(bg.mesh.m[1][1]==5);
        if(test==1)approval=0;
        if(test==2)++f.mBsPcId;
        if(test==3)active=nullptr;
        if(test==4){f.actor_status=128;f.actor_condition=4;}
        phase(true);fire::daMflft_Execute(&a);
        CHECK(a.mLiftUpTimer==(test?0:4) && bg.mesh.m[1][1]==(test?1:5));
        if(test)CHECK(a.current.pos.y==490 && a.speed.y==-15);
        else {
            const float end=a.current.pos.y;
            CHECK(end>500 && a.speed.y==-5);
            Flame_Method_Execute(&f);
            CHECK(a.current.pos.y==end && a.mLiftUpTimer==4 && f.mbLiftingObj);
            near(a.mLiftUpRate,.30);
        }
        approval=1;active=nullptr;deck=nullptr;
    }
    for(float gap:{199.f,200.f,201.f}){
        mflft_class a{};dBgW bg{};a.pm_bgw=&bg;bg.base=&a.mBgMtx;
        a.mBsPcId=6500+unsigned(gap);a.current.pos.y=a.home.pos.y=500;
        cXyz target{0,500+gap,0};const int prior=shocks;
        phase(false);a.setLiftUp(&target);fire::daMflft_Execute(&a);
        CHECK(bg.mesh.m[1][1]==(gap<200?5:1) && shocks==prior);
        phase(true);dt=1;a.setLiftUp(&target);dt=.5f;fire::daMflft_Execute(&a);
        CHECK(shocks==prior+(gap<200) && a.mLiftUpTimer==(gap<200?4:0));
    }
}
}
namespace gust {
#include "atstep.inc"
struct dBgS_LinChk {
    struct {cXyz mEnd;} mLin;
    void Set(cXyz*,cXyz* end,void*){mLin.mEnd=*end;}
};
struct World {
    float wall=1.e9f;
    bool LineCross(dBgS_LinChk* p){
        if(p->mLin.mEnd.z<=wall)return false;
        p->mLin.mEnd.z=wall;
        return true;
    }
} world;
World* dComIfG_Bgsp(){return &world;}
struct {struct {float sin=0,cos=1;} m[1];} l_collisionSinCos;
using dCcD_Sph=Shape;
namespace LinkCollisionConstants { enum {daPyProc_FAN_GLIDE_e=1,CL_JNT_LINK_ROOT_e=0}; }
Mtx34 root;
Mtx34* lk_getAnmMtx(int,int){return &root;}
void fcpy_l(u32,u32){CHECK(false);}
int registrations=0,masses=0;
void LinkCollision_setCollider(Shape*){++registrations;}
void LinkCollision_setMass(Shape*){++masses;}
bool lk_t60FrameStep(){return tick;}
struct Link:fopAc_ac_c {
    Shape mFanWindCps,mFanWindSph;
    int mFanWindSphTimer=3,mCurProc=0,mpCLModel=0;
    cXyz mEnd;
    int mFanWindTimer=10,mFanWindAngleY=0,mFanWindAngleX=0;
    dBgS_LinChk mArrowLinChk;
    Link& LinkCollisionCapsule(Shape&){return *this;}
    Link& LinkCollision(Link* p){return *p;}
    void swing(){
        #include "swing.inc"
        mEnd=*windEnd;
    }
    bool send(){
        cXyz start,end;
        auto* p94=&start;auto* p88=&end;
        bool gustHold=false;
        #include "gust.inc"
        return gustHold;
    }
    void pulse(){
        #include "sphere.inc"
    }
};
void controls(){
    Link link{};linkActor=&link;slotZero=&link;
    link.mBsPcId=3405;
    fopAc_ac_c other{};other.shape_angle.y=-32768;
    unsigned serial=8200;
    for(bool later:{false,true})for(int which=0;which<8;++which){
        klft_class a{};dBgW bg{};a.mpBgW=&bg;bg.base=&a.mBgMtx;
        a.mBsPcId=++serial;a.mPathDir.z=-1000;a.mPos=50;
        a.mHimoTop[0]={800,0,0};a.mHimoTop[1]={-800,0,0};
        for(auto& s:a.mWindSph)s.mSph.mRadius=130;
        slotZero=&link;link.shape_angle.y=0;
        link.current.pos={0,-670,which==1?-920.f:-919.f};
        link.swing();CHECK(link.mEnd.y==-600 && link.mFanWindTimer==10);
        // With sag and receiver offset the target is (0,-600,-500).
        // First half reaches z=-819. Combined radius 320, tangent misses.
        if(which==2)world.wall=-850;
        if(which==3)a.mSph.mObjTg.mSPrm=1;
        if(which==4)a.mSph.mTgType=0;
        phase(false);
        if(!later)link.send();
        daKlft_Execute(&a);
        if(later)link.send();
        near(a.mCenter.y,-600);near(a.mCenter.z,-500);
        if(which==5)++a.mBsPcId;
        if(which==6)++link.mBsPcId;
        if(which==7)slotZero=&other;
        phase(true);daKlft_Execute(&a);
        world.wall=1.e9f;
        if(which && which!=7){
            CHECK(!a.mHitTimer && !a.mSpeed && a.mPos==50);
            continue;
        }
        near(a.mSpeed,-.005);near(a.mPos,49.99625);CHECK(a.mHitTimer==60);
        // Same target on the closing full sweep must not buy another impulse.
        a.mSph.hit=true;
        phase(false);daKlft_Execute(&a);
        near(klftContacts[6].position,49.99);
        phase(true);daKlft_Execute(&a);
        CHECK(a.mHitTimer==59);near(a.mSpeed,-.015);
    }
    // A previous closing center strike. Boarding before the next motor
    // sample changes its sign. A later board cannot rewrite that sample.
    for(bool later:{false,true})for(bool stay:{false,true}){
        klft_class a{};dBgW bg{};a.mpBgW=&bg;bg.base=&a.mBgMtx;
        a.mBsPcId=++serial;a.mPathDir.z=-1000;a.mPos=50;
        slotZero=&link;link.current.pos={0,-200,-500};link.old.pos=link.current.pos;
        link.mFanWindSphTimer=3;link.shape_angle.y=0;
        phase(true);daKlft_Execute(&a);link.pulse();
        // A downward sweep ends 200 below its +70 launch point.
        CHECK(std::abs(a.mCenter.y-(link.current.pos.y+70-200))<250+70);
        a.mSph.hit=true;
        phase(false);
        if(!later)ride_call_back(&bg,&a,&link);
        daKlft_Execute(&a);
        if(later)ride_call_back(&bg,&a,&link);
        near(bg.mesh.m[2][3],-500+(later?.0375:-.0375));
        slotZero=&other;link.shape_angle.y=-32768;
        phase(true);if(stay)ride_call_back(&bg,&a,&link);
        daKlft_Execute(&a);near(a.mSpeed,later?-.01:.01);
        near(a.mPos,later?49.99:50.01);CHECK(a.mHitTimer==60);
    }
    linkActor=slotZero=&player;
}
void run(){
    Link link{};
    linkActor=&link;
    klft_class a{};dBgW b{};a.mpBgW=&b;b.base=&a.mBgMtx;
    a.mBsPcId=467;a.mPos=50;a.mPathDir.z=-1000;
    a.mHimoTop[0]={800,0,0};a.mHimoTop[1]={-800,0,0};
    for(auto& s:a.mWindSph)s.mSph.mRadius=130;
    phase(false);daKlft_Execute(&a);
    link.mEnd=a.mCenter;link.mEnd.z-=419;
    const float start=link.mEnd.z;
    CHECK(link.send() && link.mFanWindTimer==10 && link.mEnd.z==start);
    auto& g=klftGusts[0];CHECK(g.mask==0xb && g.dz==100 && g.radius==70);
    CHECK(g.touches(a.mSph,a.mCenter));
    link.mEnd.z-=1;link.send();CHECK(!g.touches(a.mSph,a.mCenter));
    link.mEnd.z=start;world.wall=start+50;link.send();CHECK(!g.touches(a.mSph,a.mCenter));
    world.wall=1.e9f;link.send();
    // Move past the sampled sphere before the next poll.
    link.mFanWindSph.mSph.mRadius=70;link.current.pos={800,35,199};
    link.pulse();
    CHECK(link.mFanWindSphTimer==3 && !masses && !registrations);
    fork60::liftwind::Contact brief{};
    brief.begin(&a,0,false);
    phase(true);CHECK(!link.send());
    CHECK(brief.previous(&a));
    auto reused=brief;
    CHECK(brief.probe(&a,&link,klftGusts,35)==3);
    ++link.mBsPcId;CHECK(!reused.probe(&a,&link,klftGusts,35));--link.mBsPcId;
    link.current.pos.z=201;
    link.pulse();CHECK(link.mFanWindSphTimer==2 && masses==1 && registrations==1);
    phase(false);
    link.pulse();CHECK(!klftGusts[1].touches(a.mWindSph[0],cXyz{800,35,0}));
    dt=1;CHECK(!link.send());dt=.5f;
    mode=0;link.send();mode=2;link.send();mode=1;
    link.mFanWindCps.mAtType=1;link.send();
    CHECK(g.step==stamp-2);
    phase(true);phase(false);CHECK(!brief.previous(&a));
    // Sphere touches only at the midpoint, before or after the lift.
    // Release before closing. No native hit flag is manufactured.
    slotZero=&link;
    for(bool later:{false,true}){
        ++a.mBsPcId;a.mSpeed=0;a.mPos=50;a.mSpeedTarget=0;
        a.mSwayAmplitude={};a.mSwayTarget={};a.mHitTimer=0;
        link.current.pos={800,35,199};
        phase(false);if(!later)link.pulse();daKlft_Execute(&a);if(later)link.pulse();
        link.current.pos.z=201;
        phase(true);daKlft_Execute(&a);CHECK(a.mHitTimer==60);near(a.mSpeed,-.05);
        near(a.mPos,49.9625);
        phase(false);daKlft_Execute(&a);
        near(klftContacts[6].position,49.9);
        phase(true);daKlft_Execute(&a);CHECK(a.mHitTimer==59 && !a.mWindSph[0].hit);
        near(a.mSpeed,-.105);
        phase(false);daKlft_Execute(&a);phase(true);daKlft_Execute(&a);
        CHECK(a.mHitTimer==58);near(a.mSpeed,-.115);
    }
    linkActor=slotZero=&player;
    // Native center response, off deck versus riding. One motor update.
    for(int ride:{0,1}){
        ++a.mBsPcId;a.mSwayAmplitude={};a.mSwayTarget={};
        a.mSpeed=0;a.mPos=50;a.mRideTimer=ride?10:0;a.mSph.hit=true;
        phase(false);daKlft_Execute(&a);
        near(b.mesh.m[2][3],-500+(ride?-.0375:.0375));
        phase(true);daKlft_Execute(&a);near(a.mSpeed,ride?.01:-.01);
        CHECK(a.mHitTimer==60);
    }
}
}
#include "hybrid_rope_hint.h"

// A Link instance can inherit shared gust model data from another instance.
// Execute the actual visibility/draw block and HD skeletal binding with a
// controller probe. Never dereference the old calculator during rebinding.
namespace gust_draw {
struct Controller { float frame=-1; };
struct Backend { Controller* mController; bool methods=true; };
struct Joint { Backend* mBck; };
struct HdAnmModel { Joint* mJointBinding; };
struct J3DModel {
    HdAnmModel data;
    HdAnmModel* getModelData(){return &data;}
    J3DModel* get(){return this;}
};
struct HdBckAnm {
    Backend mBackend;
    float frame=0;
    void entry(HdAnmModel*,float);
    void entry(HdAnmModel* data){entry(data,frame);}
};
void calculateController(Controller* c,float frame){c->frame=frame;}
#include "gust_bind.inc"
struct mDoExt_brkAnm { struct { float mFrame=10, mEnd=10; } mFrameCtrl; };
struct PlayerModelState {
    J3DModel mpYuchw00Model;
    HdBckAnm mYuchw00Bck;
    mDoExt_brkAnm mYuchw00Brk{};
};
struct daPy_lk_c {
    PlayerModelState models;
    PlayerModelState* mD90=&models;
    int draws=0;
    BOOL checkHDAnmNotEnd();
    void updateDLSetLight(J3DModel* m,int){
        auto* calc=m->data.mJointBinding->mBck;
        CHECK(calc && calc->methods && calc==&models.mYuchw00Bck.mBackend);
        CHECK(calc->mController->frame==models.mYuchw00Bck.frame);
        ++draws;
    }
    void draw(){
        #include "gust_draw.inc"
    }
};
#include "gust_visible.inc"
void run(){
    Controller old{},current{};
    Backend previous{&old,false};
    Joint root{&previous};
    daPy_lk_c e{{J3DModel{HdAnmModel{&root}},HdBckAnm{Backend{&current}}}};
    auto& bck=e.models.mYuchw00Bck;
    auto& fade=e.models.mYuchw00Brk.mFrameCtrl;
    e.draw();
    CHECK(!e.draws && root.mBck==&previous && current.frame==-1);
    fade.mFrame=0;
    e.draw(); // launch on the held step, before any ordinary animation play
    CHECK(bck.frame==0 && current.frame==0 && e.draws==1);
    bck.frame=1;
    bck.entry(e.models.mpYuchw00Model.getModelData());
    e.draw();e.draw();
    CHECK(bck.frame==1 && current.frame==1 && e.draws==3);
    previous.methods=true;
    root.mBck=&previous; // valid but belongs to a previous Link
    bck.frame=3.5f;
    e.draw();
    CHECK(current.frame==3.5f && old.frame==-1 && e.draws==4);
    root.mBck=nullptr;
    fade.mFrame=9.5f;
    e.draw();
    CHECK(e.draws==5);
    fade.mFrame=9.501f;e.draw();
    CHECK(e.draws==5 && bck.frame==3.5f);
}
}

int main(){
    gust_draw::run();
    gust::run();gust::controls();
    geyser::run(false);geyser::run(true);geyser::cancellation();shocks=splashes=ropes=0;
    wood();flame();riders(false);riders(true);reuse();ice();admission();
    iceControls();damage(true);damage(false);
    for(bool first:{false,true})for(bool mid:{false,true}){
        geyser::room2(first,mid,true);
        geyser::room2(first,mid,false);
    }
    rope_hint::run();
    return hybridResults();
}
