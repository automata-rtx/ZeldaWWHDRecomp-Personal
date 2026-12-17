// Engine doubles for the extracted actor functions. Mesh motion and passenger
// correction use the original functions from cases.inc.
constexpr int TRUE=1,fpcNm_KNOB00_e=0x131,dEvtCmd_INDEMO_e=2,dEvtCmd_INDOOR_e=3,FN_SEARCH_BY_ID=1;
constexpr int fpcNm_BOMB_e=2;
struct Place { cXyz pos{}; csXyz angle{}; int roomNo=0; };
struct fopAc_ac_c {
    int mProcName=0; u32 address=100,mBsPcId=7,mParameters=0,mNoResetFlg0=0;
    struct { int mCommand=0; } eventInfo{};
    Place current{},old{},home{};
    csXyz shape_angle{};
    float speedF=0;
    int demoActorID=0;
    cXyz scale{1,1,1},eyePos{};
};
using daPy_py_c=fopAc_ac_c;
struct dComIfG_inf_c { struct { Ptr<fopAc_ac_c> mpPlayerPtr[1]; u32 mPlayerStatus[1][1]; } play; } game;
dComIfG_inf_c* dComIfGp_get(){return &game;}
struct dBgW {} deckBG;
struct daObj_Ikada_c;
namespace daObjPirateship { struct Act_c; }
using Ship=daObjPirateship::Act_c;
struct J3DModel {
    cXyz mBaseScale;
    Mtx34 mBaseTransformMtx;
    Mtx34* getBaseTRMtx(){return &mBaseTransformMtx;}
    void setBaseTRMtx(Mtx34* m){mBaseTransformMtx=*m;}
    void calc(){}
} model,sea;
struct {
    int moves,door,wall,play,sounds,waves,rope,lights,registrations,crew,swap,timers;
    cXyz wallPos;
    s16 wallYaw;
    int volume;
} counts;
static u32 hybrid,ridersState;
static int latches;
static cXyz attention;
namespace gabi {
u32 ea(fopAc_ac_c* p){return p?p->address:0;}
u32 ea(Ship*){return 100;}
u32 ea(daObj_Ikada_c*){return 100;}
u32 ea(dBgW*){return 72;}
template<class T> T* at(u32 a){
    if(a==88) return reinterpret_cast<T*>(&deckBG);
    CHECK(a==100+0x390);
    return reinterpret_cast<T*>(&attention);
}
template<class T,class V> void store(u32,V){CHECK(false);}
void call(u32 fn,fopAc_ac_c* door){
    CHECK(fn==0x021A3434); ++counts.door;
    counts.wallPos=door->current.pos; counts.wallYaw=door->current.angle.y;
}
void call(u32 fn,dBgW* bg){CHECK(fn==0x024F43DC && bg==&deckBG); ++counts.wall;}
int ftoi(float f){return int(f);}
float fmadds(float x,float y,float z){return std::fma(x,y,z);}
u32 guest_fn(const void*){return 1;}
}
extern "C" {
float wwhd_t60_dt;
u32 wwhd_t60_steps;
unsigned wwhd_fork_hybrid(){return hybrid;}
unsigned wwhd_fork_passengers(unsigned,unsigned){return ridersState;}
void wwhd_t60_latch_set(u32 key,u32){CHECK(key==101);++latches;}
}
namespace t60wc { u32 keyWhole(u32 a){return a|1;} }
void t60py_swap_begin(){++counts.swap;}
void t60py_swap_end(){--counts.swap;}
namespace t60w {
template<class A> struct Guard {
    bool skip=t60::dt()!=1 && !t60::tick30(),model=false;
    Guard(A*,int){}
};
}
namespace t60objw { template<class A> struct Logic { enum {kOps=1}; }; }
#include "d/actor/fork_deck.h"
namespace path_layout {
struct Point { cXyz m_position; int mArg3=255; } points[2];
struct dPath {int m_num=2; Ptr<Point> m_points{points};} path;
}
struct Platform : fopAc_ac_c {
    Ptr<dBgW> mpBgW{&deckBG,72};
    Ptr<path_layout::dPath> mpPath{&path_layout::path,16};
};
constexpr double unit=3.141592653589793/32768;
float cM_ssin(int a){return float(std::sin(s16(a&~7)*unit));}
float cM_scos(int a){return float(std::cos(s16(a&~7)*unit));}
s16 cM_atan2s(float x,float z){return s16(std::lround(std::atan2(double(x),z)/unit));}
s16 cLib_addCalcAngleS(s16* a,int target,int div,int cap,int min){
    int d=s16(target-*a);
    int step=std::min(std::abs(d),std::clamp(std::abs(d)/div,min,cap));
    *a=s16(*a+(d<0?-step:step));
    return s16(target-*a);
}
void cLib_addCalcAngleS2(s16* a,int t,int div,int cap){
    *a=s16(*a+std::clamp(s16(t-*a)/div,-cap,cap));
}
void cLib_addCalc2(float* v,float t,float rate,float cap){*v+=std::clamp((t-*v)*rate,-cap,cap);}
bool cXyz_normalizeRS(cXyz* p){
    float d=distance(*p,{}); if (!d) return false;
    p->set(p->x/d,p->y/d,p->z/d); return true;
}
bool cLib_chasePos(cXyz* p,cXyz* to,float step){
    auto delta=*to-*p;
    if (distance(*p,*to)<=step){*p=*to;return true;}
    cXyz_normalizeRS(&delta);
    p->x+=delta.x*step;p->z+=delta.z*step;return false;
}
namespace mDoMtx_stack_c { Mtx34 temp; Mtx34* get(){return &temp;} }
void PSMTXTrans(Mtx34* m,float x,float y,float z){
    *m={}; for(int i=0;i<3;++i)m->m[i][i]=1;
    m->m[0][3]=x;m->m[1][3]=y;m->m[2][3]=z;
}
void rotate(Mtx34* m,int i,int j,int a){
    for(auto& row:m->m){
        const float c=cM_scos(a),s=cM_ssin(a),x=row[i],y=row[j];
        row[i]=x*c+y*s;row[j]=y*c-x*s;
    }
}
void mDoMtx_YrotM(Mtx34* m,s16 y){rotate(m,2,0,y);}
void mDoMtx_ZXYrotM(Mtx34* m,s16 x,s16 y,s16 z){CHECK(!x&&!z);mDoMtx_YrotM(m,y);}
struct daObjPirateShipHIO_c {
    float mPathSpeed=2,mSwayHeight=10;
    s16 mSwaySpeedFalling=500,mSwaySpeedRising=250;
    int m06=0,mNoPathMove=0;
} shipHio;
struct daObjPirateship::Act_c : Platform {
    int mAppeared=1,mPiratesCreated=0,m2CA=0,mPathPntNo=0;
    int m_sail_id=0,mpSail=0,mFlagId=0,mpFlag=0,mKajiId=0,mpKaji=0;
    s16 mSwaySpeed=384,mSwayAngle=0;
    J3DModel *mModel=&model,*mSeaModel=&sea;
    fopAc_ac_c* mpDoor=nullptr;
    u32 mDoorId=42;
    struct {void play(){++counts.play;}} mSeaBtk;
    void set_mtx(); void setDeckMtx(bool); int _execute();
    bool demo_move(){return demoActorID!=0;}
    void CreateWave(){++counts.waves;}
    void SetWave(){++counts.waves;}
    void DeleteWave(){++counts.waves;}
    void sound_proc(){++counts.sounds;}
    void pirateCreate(int){++counts.crew;}
};
static BgSystemHD::dBgW deckMesh;
static cXyz foot{0,0,64},vertex;
static cBgD_Mesh deckData{1,{&foot}};
void moveDeck(Mtx34* m){
    ++counts.moves;
    deckMesh.pm_base={m};deckMesh.pm_bgd={&deckData};deckMesh.pm_vtx_tbl={&vertex};
    deckMesh.Move();
}
int pirateshipMoveBGExecute(Ship* a){moveDeck(a->mModel->getBaseTRMtx());return 1;}
struct cBgS_PolyInfo {};
struct PirateshipGroundCheck : cBgS_PolyInfo {};
struct dBgS {
    float GroundCross(void*){return 0;}
    void Regist(dBgW*,Ship*){++counts.registrations;}
} scene;
void groundInit(void*,Ship*){} void groundDestroy(void*){}
dBgS* dComIfG_Bgsp(){return &scene;}
int pirateshipGroundRoom(dBgS*,void*){return 1;}
void pirateshipAssert(const char*,int,const char*){CHECK(false);}
namespace dSv_event_flag_c { enum {UNK_0310,UNK_0001}; }
bool eventBit(int){return true;}
struct {int values;} create_idx_tbl_1stIsland_demo;
void searchPart(int,int){}
struct {int initialized; cXyz pos;} l_doorOffset;
fopAc_ac_c* fopAcIt_Judge(int,u32*){return nullptr;}
void pirateshipDoorSetPos(fopAc_ac_c* d,cXyz* p,int yaw){
    if (d->eventInfo.mCommand==2||d->eventInfo.mCommand==3) return;
    d->current.pos=*p;d->current.angle.y=s16(yaw);
}
#define l_HIO shipHio
#include "chase.inc"
void dLib_pathMove(cXyz* p,int* i,path_layout::dPath* path,float,u32,Ship* a){
    auto* b=path->m_points.get();
    if (path_move_call_back(p,&b[*i].m_position,&b[1-*i].m_position,a)) *i=1-*i;
}
#include "d/actor/fork_deck_pirate.h"
#include "ship.inc"
#undef l_HIO

#define REG_F(i,j) 0.f
#define REG_S(i,j) 0
struct IkadaWave {s16 mRotX,mRotZ,mAnimX,mAnimZ,mAngX,mAngZ;};
struct IkadaEmitter {float mGlobalDynamicsScale[3],mGlobalParticleScale[2];};
struct daObj_Ikada_HIO_c {
    s16 mTerry1StopDistance=1000,mTerry1StopDistanceShip=3000,mTerry3StopDistance=1000,mPlayerStopDistance=6000;
    float mVelocityTargetTerry1=12,mVelocityTargetTerry3=15,mVelocityTargetTerry3Near=30;
    float mSvOffsX[4]{},mSvWaveOffsX=0,mSvTrackOffsX=0,mShipOffsY_Attention=0,mShipOffsY_Eye=0;
    float mTerryWaveOffsY=0,mTerryWaveOffsZ=0,mTerryTrackOffsZ=0,mBombSmokeHeight=0,mFlagScale=0;
    cXyz mFlagOffset{};
    int mDebugNoPathMove=0,mbNoRotAnim=0;
} l_HIO;
struct daObj_Ikada_c : Platform {
    enum {MODE_PATH_MOVE_e=8,MODE_STOP_e,MODE_PATH_MOVE_TERRY_e,MODE_STOP_TERRY_e,MODE_STOP_BOMB_TERRY_e};
    enum {PROC_INIT_e,PROC_EXEC_e,MODE_CRANE_TURN_e=5};
    int mType=1,mbIsLinkRiding=0,initCount=0,mPathId=0,mPlayerNearby=0,mCurMode=10,mPrevMode=0;
    int mbCraneMode=0,mTimer=30,mStopTimer=100,mCurPathPoint=0,mObjAcch=0,mHDMotionMode=0;
    int mBombSmokeAngle=0,mBombSmokeTimer=0,mFrame=0,mSvId[4]{};
    s16 mLinkRideRockAmpl=0,mLinkRideRockTimer=0,mWaveAnimTimer=0,mHDPitch=0,mHDRoll=0,mLightRotY=0,mLightRotX=0;
    float mVelocityFwdTarget=0,mHDWaterOffset=5,mLightPower=1,mFlagScale=1;
    u32 mFlagPcId=~0u;
    cXyz mCurPathP0{},mCurPathP1{},mPathPosTarget{},mSePos{},mBombSmokePos{},mFlagOffset{},mWavePos{},mTrackPos{},mFirePos{};
    csXyz mBombSmokeRot{},mJointRot[1]{};
    IkadaWave mWave{};
    Ptr<J3DModel> mpModel{&model};
    Mtx34 mMtx{},mLightMtx{};
    struct {u32 mpEmitter=0;} mBombSmokeEasterEgg;
    struct {int mStop;} mTrackCallBack{},mWaveLCallback{},mWaveRCallback{},mSplashCallBack{};
    struct {struct {float mFrame;} mFrameCtrl;} mBckAnm{};
    struct {cXyz mPos; int mColorR,mColorG,mColorB; float mFluctuation;} mPLight{};
    void _ride(fopAc_ac_c*);
    int _execute(); void setMtx(); void setDeckMtx(bool);
    int _pathMove(cXyz*,cXyz*,cXyz*); void pathMove();
    void modePathMoveTerry(); void modeStopTerry();
    void epProc(){++counts.lights;} void setWave(){++counts.waves;} void setRopePos(){++counts.rope;}
    void setCollision(){} bool checkTgHit(){return false;}
    void modeProc(int proc,int mode){
        if(proc==PROC_INIT_e){++initCount;mCurMode=mode;return;}
        CHECK(mode==13);
        if(mCurMode==10) modePathMoveTerry();
        else if(mCurMode==11) modeStopTerry();
        else if(mCurMode==12){mVelocityFwdTarget=0;pathMove();}
    }
};
static float playerDistance=7000;
float searchPlayerDistance(daObj_Ikada_c*){return playerDistance;}
static int restTime=1;
int ikadaApi_daBomb_c_getBombRestTime(fopAc_ac_c*){return restTime;}
void ikadaApi_subtractVector(cXyz* a,cXyz* r,cXyz* b){*r=*a-*b;}
#define ikadaApi_cXyz_normalizeRS cXyz_normalizeRS
#define ikadaApi_cM_atan2s cM_atan2s
#define ikadaApi_cLib_addCalcAngleS cLib_addCalcAngleS
#define ikadaApi_cLib_chasePosXZ cLib_chasePos
#define ikadaApi_setTranslationMatrix PSMTXTrans
#define ikadaApi_rotateY mDoMtx_YrotM
#define ikadaApi_transformVector PSMTXMultVec
#define ikadaApi_copyMatrix PSMTXCopy
void ikadaApi_cLib_addCalcPosXZ2(cXyz* p,cXyz* q,float r,float limit){
    float dx=q->x-p->x,dz=q->z-p->z;
    float d=std::hypot(dx,dz);
    if(d*r>limit) r=limit/d;
    p->x+=dx*r; p->z+=dz*r;
}
int ikadaApi_cLib_targetAngleY(cXyz* p,cXyz* q){return cM_atan2s(q->x-p->x,q->z-p->z);}
void pathMove_CB(){}
void ikadaApi_dLib_pathMove(cXyz* p,int* i,u32,u32,daObj_Ikada_c* a,float){
    auto* b=a->mpPath->m_points.get();
    if(a->_pathMove(p,&b[*i].m_position,&b[1-*i].m_position))*i=1-*i;
}
float cM_rndF(float){CHECK(false);return 0;}
float std_sqrtf(float v){return std::sqrt(v);}
float PSVECSquareMag(cXyz* v){return v->x*v->x+v->y*v->y+v->z*v->z;}
int ikadaApi_calcTimer(int* timer){++counts.timers;return *timer?--*timer:0;}
void ikadaApi_dPa_followEcallBack_end(void*){CHECK(false);}
void ikadaApi_dPa_waveEcallBack_remove(void*){}
void ikadaApi_dPa_splashEcallBack_remove(void*){}
int ikadaApi_dComIfGp_getReverb(int){return 0;}
void ikadaApi_startSound(int,cXyz*,int v,int){++counts.sounds;counts.volume=v;}
int ikadaApi_fopAcIt_Judge(int,u32*){return 0;}
int ikadaApi_fopAcM_checkCullingBox(Mtx34*,float,float,float,float,float,float){return 0;}
float ikadaApi_getWaterY(cXyz*,int*){return 10.f;}
void ikadaApi_dLib_waveRot(cXyz*,IkadaWave* w,float){
    w->mAnimX+=400;w->mAnimZ+=430;
    w->mRotX=s16(100*cM_ssin(w->mAnimX));w->mRotZ=s16(100*cM_scos(w->mAnimZ));
}
void ikadaApi_mDoMtx_XYZrotM(Mtx34* m,int x,int,int z){rotate(m,1,2,x);rotate(m,0,1,z);}
void ikadaApi_rotateX(Mtx34* m,int x){rotate(m,1,2,x);}
void ikadaApi_mDoMtx_stack_c_transM(float,float,float){}
void ikadaApi_mDoMtx_stack_c_scaleM(float,float,float){}
Mtx34* calc_mtx(){return mDoMtx_stack_c::get();}
void ikadaApi_mDoMtx_YrotS(Mtx34* m,s16 y){PSMTXTrans(m,0,0,0);mDoMtx_YrotM(m,y);}
void ikadaApi_MtxPosition(cXyz* p,cXyz* out){PSMTXMultVec(calc_mtx(),p,out);}
int ikadaApi_fopAcM_SearchByID(int,u32*){return 0;}
static daObj_Ikada_c* activeRaft;
void ikadaApi_dBgW_Move(u32 address){CHECK(address==72);moveDeck(&activeRaft->mMtx);}
#include "d/actor/fork_deck_raft.h"
#include "raft.inc"
void phase(bool closing,u32 mode=1,u32 riders=0,u32 steps=2){
    hybrid=mode;ridersState=riders;
    ++wwhd_t60_step_counter;
    wwhd_t60_tick30=closing;wwhd_t60_dt=1.f/steps;wwhd_t60_steps=steps;
}
template<class A> void runActor(A& a){
    float dt=wwhd_t60_dt;
    a.old=a.current;
    a._execute();
    CHECK(!counts.swap && wwhd_t60_dt==dt);
}
void bombCrossings(daObj_Ikada_c& a, fopAc_ac_c b){
    phase(false);
    a.mbIsLinkRiding=0;
    game.play.mpPlayerPtr[0]={};
    a._ride(nullptr);
    CHECK(!a.mbIsLinkRiding);
    fopAc_ac_c other=b;
    other.address=202; other.mBsPcId++;
    int n=a.initCount;
    meshSlot=256;
    a._ride(&b);
    meshSlot=5;
    a.mpBgW.p=nullptr;
    a._ride(&b);
    CHECK(a.initCount==n);
    a.mpBgW.p=&deckBG;
    a._ride(&b);a._ride(&other);a._ride(&b);
    phase(true);
    a._ride(&other);a._ride(&b);
    CHECK(a.initCount==n+2);
    ++b.mBsPcId;
    a._ride(&b);
    restTime=4;a._ride(&b);
    restTime=1;a._ride(&b);
    CHECK(a.initCount==n+4);
    ++a.mBsPcId;
    a._ride(&b);
    CHECK(a.initCount==n+5);
    // A new terminal fuse on a closing pass is also delivered only once.
    ++other.mBsPcId;
    a._ride(&other);
    phase(false);
    a._ride(&other);
    CHECK(a.initCount==n+6);
    std::puts("Hybrid Ikada ride callbacks passed: identity, fuse reset, invalid BG and alternating riders");
}
void pirateCases(){
    using namespace path_layout;
    points[0].m_position={};
    points[1].m_position={-300,0,-400};
    Ship ship;
    ship.current.angle.y=ship.shape_angle.y=32752;
    fopAc_ac_c door{};
    door.address=500;door.mBsPcId=42;door.mProcName=0x131;door.mParameters=1u<<28;
    ship.mpDoor=&door;
    counts={};
    const int heading=int(std::lround(std::atan2(-3.,-4.)/unit));
    const double travel=7*std::abs(std::cos(((heading-32816)&~7)*unit));
    for(int k=1;k<=2;++k){
        phase(k==2);
        runActor(ship);
        const int yaw=32752+32*k;
        const double t=k*.5;
        // Speed 384 eases to 376 before advancing the phase. Lookup drops
        // three low angle bits. Four ULPs at 512 cover the matrix products.
        const int bob=int(384*t-4*t*(t+1))&~7;
        const cXyz ref{float(-.6*travel*t),float(20*std::sin(bob*unit)),float(-.8*travel*t)};
        CHECK(distance(ref,ship.current.pos)<0x1p-18f);
        CHECK(ship.shape_angle.y==s16(yaw) && ship.current.angle.y==s16(yaw));
        CHECK(counts.moves==k && counts.play==k-1 && counts.sounds==k-1 && counts.crew==k-1);
        CHECK(counts.waves==2*(k-1) && counts.registrations==0);
        CHECK(ship.mSwayAngle==(k==1?0:376) && ship.mSwaySpeed==(k==1?384:376));
        const cXyz expected{ref.x+float(475*std::sin(yaw*unit)),ref.y+400,ref.z+float(475*std::cos(yaw*unit))};
        CHECK(distance(expected,door.current.pos)<0x1p-12f && door.current.angle.y==s16(yaw+32768));
        if(k==1){
            CHECK(counts.door==1 && counts.wall==1 && counts.wallYaw==16);
            CHECK(distance(expected,counts.wallPos)<0x1p-12f);
            CHECK(distance(vertex,{ref.x+float(64*std::sin(yaw*unit)),ref.y,ref.z+float(64*std::cos(yaw*unit))})<0x1p-15f);
        }
    }
    // The closing door execution belongs to knob00. Never dispatch it here.
    CHECK(counts.wall==1);
    for(int command : {2,3,0}){
        door.eventInfo.mCommand=command;
        doorSlot=256;
        phase(false);runActor(ship);
        CHECK(counts.wall==1 && counts.door==(command?1:2));
        phase(true);runActor(ship);
    }
    doorSlot=8;
    for(int change=0;change<5;++change){
        // Only the first case arrives mid-step. A long segment catches a
        // second full move erroneously added to the earlier half move.
        points[1].m_position={0,0,change?200.f:2.f};
        Ship near;
        counts={};
        phase(false);runActor(near);
        CHECK(near.current.pos.z==(change?3.5f:2.f) && near.mPathPntNo==0);
        if(change==3) near.demoActorID=1;
        if(change==4) meshSlot=256;
        phase(true,1,change<3?change:0);runActor(near);
        CHECK(near.current.pos.z==(change==3?0:change?7:2) && near.mPathPntNo==(change==0));
        meshSlot=5;
    }
    Ship replacement;
    phase(false);runActor(replacement);
    ++replacement.mBsPcId;
    phase(true);runActor(replacement);
    CHECK(replacement.current.pos.z==10.5f); // address reused, no inherited start
    for(int condition=0;condition<7;++condition){
        Ship still;
        counts={};latches=0;
        if(condition==0) still.mpPath.p=nullptr;
        shipHio.mNoPathMove=condition==1;
        still.demoActorID=condition==2;
        still.mAppeared=condition!=3;
        phase(false,condition==4?0:condition==5?2:1,condition==6?1:0);
        runActor(still);
        CHECK(!counts.moves && !counts.sounds && !counts.crew && !counts.play);
        CHECK(latches==(condition<2));
        if(condition<2){
            phase(true);runActor(still);
            CHECK(counts.moves==1 && counts.sounds==1 && counts.crew==1 && !still.current.pos.z);
        }
        shipHio.mNoPathMove=0;
    }
    Ship arrival;arrival.mAppeared=0;arrival.demoActorID=1;
    counts={};phase(false);runActor(arrival);
    CHECK(!counts.registrations&&!counts.moves);
    phase(true);runActor(arrival);
    CHECK(counts.registrations==1&&counts.moves==1);
    phase(true,0,0,1);runActor(arrival);
    CHECK(counts.registrations==1&&counts.moves==2);
}

// Closed-form sum of the discrete path target followed by a 1% hull chase.
// Independently continue the geometric sums to fractional design ticks.
double hull(double q,double v,double goal,double t){
    const double r=.99,s=.9,R=std::pow(r,t),S=std::pow(s,t);
    const double A=(v-goal)*s/(1-s);
    return (q+A)*(1-R)+goal*(t-r*(1-R)/(1-r))-(1-r)*A*s*(S-R)/(s-r);
}
void raftCases(){
    path_layout::points[1].m_position={0,0,50000};
    for(int variant=0;variant<6;++variant){
        daObj_Ikada_c a;
        activeRaft=&a;
        counts={};
        const float start=variant==0?0:variant==1?12:variant==2?16:variant==3?4:variant==4?24:8;
        const float goal=variant==2||variant==4?0:12;
        const float q=variant>=3?5000:variant==0?0:100;
        a.mCurMode=goal?10:11;
        playerDistance=goal?7000:500;
        a.speedF=start;
        a.mPathPosTarget.z=q;
        a.current.pos.y=10;
        const float end=start+std::clamp((goal-start)*.1f,-2.f,2.f);
        for(int k=1;k<=2;++k){
            phase(k==2,1,variant==5&&k==2?2:0);
            runActor(a);
            const double t=k*.5;
            const bool capped=variant==4;
            const double v=capped?start-2*t:goal+(start-goal)*std::pow(.9,t);
            const double travel=capped?start*t-t*(t+1):goal*t+(start-goal)*9*(1-std::pow(.9,t));
            const double z=variant>=3?travel:hull(q,start,goal,t);
            const double y=10+(5+(goal&&start>1?t:0))*std::sin(512*t*unit);
            // 4 ULPs at the maximum 32-unit speed, including conversion
            // through single-precision guest math. Reject a linear midpoint.
            CHECK(std::abs(a.current.pos.z-z)<0x1p-16);
            CHECK(std::abs(a.current.pos.y-y)<0x1p-18);
            CHECK(std::abs(a.speedF-v)<0x1p-17);
            CHECK(a.mMtx.m[2][3]==a.current.pos.z && a.mMtx.m[1][3]==a.current.pos.y);
            CHECK(a.mPathPosTarget.z==(k==1?q:q+end));
            CHECK(a.mWave.mAnimX==400*(k-1) && a.mWave.mAnimZ==430*(k-1));
            CHECK(a.mLinkRideRockTimer==k-1 && a.mWaveAnimTimer==512*(k-1));
            CHECK(counts.lights==k-1 && counts.sounds==k-1 && counts.moves==k);
            CHECK(a.mTimer==(k==1?30:goal?29:300));
            if(variant==0 && k==1) CHECK(std::abs(z-.5*.01*(q+end))>.001);
            if(k==2) CHECK(counts.volume==int(std::hypot(z,y-10)/30*100));
        }
    }
    playerDistance=7000;
    daObj_Ikada_c a;
    activeRaft=&a;
    counts={};
    a.speedF=12; a.mPathPosTarget.z=400;
    phase(false);runActor(a);
    a.current.pos.z=200; // explicit placement survives the closing calculation
    phase(true);runActor(a);
    CHECK(std::abs(a.current.pos.z-202.12f)<0x1p-15f);
    a.mTimer=1;playerDistance=500;
    const float stopped=a.current.pos.z;
    phase(false);runActor(a);
    CHECK(a.current.pos.z==stopped && a.mTimer==1);
    phase(true);runActor(a);
    CHECK(a.current.pos.z==stopped && a.mCurMode==11 && a.initCount==1);
    a.mType=4;a.mCurMode=0;a.mpPath.p=nullptr;
    phase(false);runActor(a);CHECK(!counts.rope);
    phase(true);runActor(a);CHECK(counts.rope==1);
    playerDistance=7000;
}
void boarding(){
    // A point descending at .5 per tick meets a rising deck near its
    // origin. Isolate the vertical wave and turn from pitch and roll.
    l_HIO.mbNoRotAnim=1;
    profile=0x44;
    path_layout::points[1].m_position={50000,0,0};
    fopAc_ac_c link{};
    link.address=1000;
    game.play.mpPlayerPtr[0]={&link,link.address};
    for(double height : {10.25,10.6,10.8}){
        daObj_Ikada_c a;
        activeRaft=&a;
        a.speedF=12;
        a.current.angle.y=16384;
        a.shape_angle.y=32752;
        a.mPathPosTarget.x=1188;
        fork60::passengers::Motion support;
        Carrier mesh(deckMesh);
        csXyz facing{},heading{};
        cXyz feet{};
        int boarded=0;
        for(int k=1;k<=2;++k) {
            phase(k==2);
            runActor(a);
            carrierYaw=a.shape_angle.y;
            const double t=k*.5;
            const double floor=10+(5+t)*std::sin(t*512*unit);
            const int yaw=32752-128*k;
            const cXyz point{float(12*t+64*std::sin(yaw*unit)),float(floor),float(64*std::cos(yaw*unit))};
            CHECK(distance(vertex,point)<0x1p-15f && carrierYaw==s16(yaw));
            wwhd_t60_exec_proc=1000;
            auto* start=support.previous(100,7,72,5,1010,1000+0x314);
            if(boarded) {
                CHECK(start);
                support.correct(*start,&mesh,[&]{
                    dBgS_MoveBGProc_TypicalRotY(&deckMesh,nullptr,nullptr,1,&feet,&heading,&facing);
                });
                CHECK(distance(feet,point)<0x1p-14f && heading.y==-128 && facing.y==-128);
            } else {
                CHECK(!start);
                if(height-.5*t>floor) continue;
                boarded=k;
                feet=vertex;
                CHECK(!facing.y && !heading.y);
            }
            support.probe(1010,1000+0x314);
            CHECK(support.board(100,7,&mesh,1000,1010));
            a._ride(&link);
            CHECK(a.mbIsLinkRiding);
        }
        CHECK(boarded==(height==10.25?1:height==10.6?2:0));
        CHECK(a.mTimer==(boarded==1?30:29));
        support.reset(5);
        phase(false);runActor(a);
        CHECK(!a.mbIsLinkRiding && !support.previous(100,7,72,5,1010,1000+0x314));
        phase(true);runActor(a);
        CHECK(a.mTimer==(boarded==1?29:28));
    }
    l_HIO.mbNoRotAnim=0;
    // Contact before the carrier runs. A short load tilts the midpoint
    // but cannot keep the occupied flag set through a later empty sample.
    daObj_Ikada_c a;
    activeRaft=&a;
    a.mpPath.p=nullptr;a.mPathId=255;
    link.current.pos.x=128;
    phase(false);a._ride(&link);runActor(a);
    CHECK(a.shape_angle.z==s16(100*cM_scos(215))+s16(60*cM_ssin(256))-32);
    CHECK(!a.mbIsLinkRiding && !a.mHDRoll);
    phase(true);runActor(a);
    CHECK(!a.mHDRoll && a.mTimer==29);
    phase(false);runActor(a);
    phase(true);a._ride(&link);runActor(a);
    CHECK(a.mHDRoll==-64 && !a.mbIsLinkRiding && a.mTimer==30);
    game.play.mpPlayerPtr[0]={};
}
void deckActors(){
    pirateCases();raftCases();boarding();
    std::puts("Hybrid deck actors passed: motion, door, binding changes, boarding and release");
    hybrid=0;
}
