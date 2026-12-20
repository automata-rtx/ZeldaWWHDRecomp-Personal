// The fixture compiles the ship procedures and fopAcM movers from the tree.
// Input, wind, mast animation, sound and collision are controlled services.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <type_traits>
#include "hybrid_checks.h"
#include "../runtime/src/mods/traversal.h"
#include "d/fork_hybrid.h"
using f32=float; using s16=short; using s32=int; using u32=unsigned;
using u8=unsigned char; using u16=unsigned short; using BOOL=int;
template<class T> using be=T;
static unsigned mode=1;
extern "C" {
unsigned wwhd_fork_hybrid(){return mode;}
unsigned wwhd_t60_step_counter, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_steps=2;
float wwhd_t60_dt=.5f;
}
constexpr int TRUE=1,FALSE=0,MODE_STEER_MOVE_e=1,MODE_PADDLE_MOVE_e=2,PART_STEER_e=1,
    PART_WAIT_e=0,dRes_INDEX_SHIP_BCK_FN_MAST_ON2_e=2;
enum {daSFLG_SAIL_ON_e=1,daSFLG_FLY_e=2,daSFLG_JUMP_e=4,daSFLG_JUMP_OK_e=8,
      daSFLG_UNK80000000_e=16,daSFLG_UNK100_e=32};
struct cXyz { float x=0,y=0,z=0; };
struct Angle { short y=0,x=0,z=0; };
using csXyz=Angle;
static int fireEdge, equipped, ammo, attempts, fired, locks, empty, status=0x3f;
static bool failSpawn, rlock, eventActive, leaveCannon;
constexpr int MODE_CANNON_e=3, dItemNo_BOMB_BAG_e=7, daSFLG_SHOOT_CANNON_e=64;
namespace ShipProcedure { constexpr int procCannon=3; }
namespace ShipExecTarget = ShipProcedure;
namespace ShipExecSound { constexpr int JA_SE_LK_SHIP_CANNON_FIRE=8; }
namespace shipTail { constexpr int JA_SE_ITEM_TARGET_OUT=9, JA_SE_LK_SHIP_CANNON_MOVE=10; }
static int dComIfGp_getDoStatus(){return status;}
static int dComIfGp_getSelectItem(int i){return i==equipped ? dItemNo_BOMB_BAG_e : 0;}
static int dComIfGs_getBombNum(){return ammo;}
static bool CPad_CHECK_TRIG_X(int){return fireEdge&1;}
static bool CPad_CHECK_TRIG_Y(int){return fireEdge&2;}
static bool CPad_CHECK_TRIG_Z(int){return fireEdge&4;}
static bool CPad_CHECK_TRIG_HD1(int){return fireEdge&8;}
static bool CPad_R_LOCK_BUTTON(int){return rlock;}
static bool ship_isCameraInverted(){return false;}
static void mDoAud_seStart_simple(int s){assert(s==shipTail::JA_SE_ITEM_TARGET_OUT); ++empty;}
struct Wall { bool ChkWallHit(){return false;} int GetWallAngleY(){return 0;} };
static float wind=.5f, trigger, mast=20;
static bool jump, swift, obstacle, brake, ride=true;
static int sounds, launches, apex;
static cXyz windDir{0,0,1};
struct daShip_c {
    short mProcVar0=0,mProcVar1=0,mCannonAngleX=0x3000,mCannonAngleY=0,m03A8=0;
    float mForceMoveRate=0;
    cXyz mCannonPos;
    struct { struct { float mRate,mFrame; } mFrameCtrl; } head;
    decltype(head)* mpHeadAnm=&head;
    int proc=0;
    void setProc(int v){proc=v;}
    bool isProc(int v){return proc==v;}
    BOOL procCannon_init();
    BOOL procCannon();
    void cannonSpawn();
    unsigned mBsPcId=1, flags=daSFLG_SAIL_ON_e;
    int mCurMode=1,mLandTimer=0,mPart=1,mBodyAnmFileIdx=2,mSwiftSailActive=0,mpGrid=0;
    int mTornadoActor=0,mWhirlActor=0,mAcchCirNum=0,mPitchOffsetSpeed=0,mControllAngleSpeed=0;
    float mTargetSpeed=10000,mStickMVal=0,speedF=0,mFwdVel=0,mSailScale=0,mJumpRate=0;
    float gravity=-2.5f,maxFallSpeed=-150;
    short mTillerAngle=0,mStickMAng=0,mControllAngle=0,mWaveAngleX=0;
    cXyz speed,mSailPos,start,mBeltSpeed;
    Angle shape_angle;
    struct { cXyz pos; Angle angle; } current;
    struct { cXyz m_cc_move; } mStts;
    Wall mAcch,mAcchCir[1];
    struct { int get(){return 0;} } mpBodyAnm;
    void onStateFlg(int bits){flags|=bits; launches+=!!(bits&daSFLG_JUMP_e); apex+=!!(bits&daSFLG_UNK100_e);}
    bool checkStateFlg(int bits){return flags&bits;}
    bool checkNextMode(int m){return m==MODE_CANNON_e && leaveCannon;}
    bool checkFrontObstacle(){return obstacle;}
    void seStart(int s,cXyz*){++sounds; fired+=s==ShipExecSound::JA_SE_LK_SHIP_CANNON_FIRE;}
    void setControllAngle(short a){mControllAngle=a;}
    void setSailAngle(){}
    void setPartOnAnime(int){}
    void firstDecrementShipSpeed(float);
    float decrementShipSpeed(float);
    short getAimControllAngle(short);
    void setMoveAngle(short);
    void setSelfMove(int);
    BOOL procSteerMove();
    BOOL procPaddleMove();
    void move();
};
namespace shipTail {
constexpr int SAIL_POWER_DOWN=1,SAIL_POWER_UP=2,daPyStts1_PICTO_BOX_AIM_e=4;
int playerStatus1(int){return 0;}
int eventRun(int){return eventActive;}
bool swiftSailEnabled(int){return swift;}
void setSailGridTimer(int,int){}
}
namespace shipFirst { constexpr int ACT_STATUS_STOP=1; }
int dComIfGp_ea(){return 0;}
int ship_playerStatus0(){return 0;}
bool ship_isLinkPlayer0(){return ride;}
int dComIfGp_event_runCheck(){return 0;}
int dComIfGp_getAStatus(){return 1;}
bool CPad_CHECK_HOLD_A(int){return brake;}
float CPad_GET_ANALOG_R(int){return trigger;}
bool CPad_R_LOCK_TRIGGER(int){return jump;}
int cLib_distanceAngleS(int,int){return 0;}
void hd_seStartByName(int){}
float* dKyw_get_wind_power(){return &wind;}
cXyz* dKyw_get_wind_vec(){return &windDir;}
bool ship60_swiftFlag(bool x){return x;}
float ship60_frameEndFrame(int,void*,int){return mast;}
float ship60_endRate(int,void*,int){return 1;}
bool ship60_passEnd(int,void*,int,float){return false;}
// Run the normal-sail port handler against the same weather setter as Swift.
using mods::traversal::follow_wind_angle;
static bool automatic;
static int autoWrites;
bool auto_wind(){return automatic;}
struct Cpu {};
static Cpu cpu;
static constexpr unsigned kShapeAngleY=0x32a,kTactWindSet=0x0257E490;
static void dKyw_tact_wind_set(u32,u32);
static u16 ld16(unsigned);
void guest_call(Cpu*,unsigned addr,std::initializer_list<u32> args){
    assert(addr==kTactWindSet && args.size()==2);
    ++autoWrites;
    dKyw_tact_wind_set(*args.begin(),args.begin()[1]);
}
#define PORT_SHIP(site,a,x) ((site)==0x0247E988 ? (ship_normal_sail_wind(&cpu,0), (x)) : (x))
float cLib_addCalc(float*,float,float,float,float);
// Map the direction chases back to the same vector seen by the ship.
using WeatherVector=cXyz;
static struct {
    struct {
        u16 mTactWindAngleX;
        s16 mTactWindAngleY,mEvtWindAngleX,mEvtWindAngleY;
        u8 mTactWindAngleFlags,mEvtWindSet;
    } mWind;
} weather;
static struct {u16 mWindX,mWindY;} saveWind;
static auto* weatherSavePointer=&saveWind;
static auto* dKy_getWeatherEnvlight(){return &weather;}
static u32 weatherdKyw_get_wind_vec(){return 0x9FC;}
static u32 environment(){return 0;}
struct WindEntry {struct {float value; u32 bits;} sine,cosine;};
static struct {WindEntry mEntries[8192];} weatherSinCosTable;
static float* windComponent(u32 addr){
    switch(addr){
    case 0x9FC: return &windDir.x;
    case 0xA00: return &windDir.y;
    case 0xA04: return &windDir.z;
    default: assert(addr==4); return &wind;
    }
}
void weatherAddCalc(u32 addr,float t,float s,float hi,float lo){
    cLib_addCalc(windComponent(addr),t,s,hi,lo);
}
constexpr float zeroValueHD=0;
int divideSignedPPC(int a,int b){return a/b;}
float fsubs_ppc(float a,float b){return a-b;}
float fadds_ppc(float a,float b){return a+b;}
float fmuls_ppc(float a,float b){return a*b;}
namespace gabi {
template<class T> T* at(u32 addr){return windComponent(addr);}
template<> WeatherVector* at(u32 addr){assert(addr==0x9FC);return &windDir;}
template<class T> struct Local { T val{}; T* get(){return &val;} T* operator->(){return &val;} };
using ::fsubs_ppc; using ::fadds_ppc; using ::fmuls_ppc;
float fmadds(float a,float b,float c){return std::fma(a,b,c);}
int ftoi(float v){return int(v);}
float fnmsubs(float a,float b,float c){return std::fma(-a,b,c);}
int guest_addr(const char*){return 0;}
unsigned ea(void*){return 0;}
}
constexpr double rad=3.141592653589793/32768;
float cM_ssin(short a){return std::sin((a&~7)*rad);}
// A transverse stick has no forward input. Host cos(pi/2) would
// otherwise inject a small positive target when the sail loses wind.
float cM_scos(short a){return std::abs(a&~7)==16384?0.f:std::cos((a&~7)*rad);}
short cM_atan2s(float x,float z){return short(std::atan2(x,z)/rad);}
u32 weatherAtan2Register(float x,float z){return cM_atan2s(x,z);}
static unsigned ship_counter, g_ship60TillerWholeStep, g_ship60YExactStep;
static unsigned& ship_exec_counter=ship_counter;
struct Ship60Start;
extern Ship60Start s_ship60MovePitch;
static struct {float dx,dz;unsigned stamp;bool valid;} s_ship60FwdPred;
constexpr bool t60ff=true;
float t60Pos0X,t60Pos0Z;
float cXyz_abs(cXyz* p){return std::hypot(p->x,p->z);}
void ship_stopWaves(daShip_c*){}
namespace t60c {
using u64=uint64_t;
constexpr unsigned kProbe=8;
bool on(){return t60::dt()!=1.f;}
unsigned frameTag(){return ship_counter;}
u64 key(float* p,int site){return uintptr_t(p)^site;}
}
using fopAc_ac_c=daShip_c;
static daShip_c* boat;
static u16 ld16(unsigned addr){assert(addr==kShapeAngleY);return boat->shape_angle.y;}
static int sincosTable;
struct ActorManagerSinCos {float sin,cos;};
daShip_c* actorMngActor(unsigned){return boat;}
template<class T> T* actorMngView(unsigned addr){
    if constexpr(std::is_same_v<T,cXyz>){
        if(addr==1+0x314) return &boat->current.pos;
        assert(addr==2); return &boat->mStts.m_cc_move;
    } else {
        static ActorManagerSinCos value;
        value={cM_ssin(addr),cM_scos(addr)};
        return &value;
    }
}
#define fopAcM_posMove(a,p) fopAcM_posMoveRegister(1,2)
#define fopAcM_posMoveF(a,p) fopAcM_posMoveFRegister(1,2)
struct ShipExecPlay { int mItemBombNumCount; };
static ShipExecPlay inventory;
static ShipExecPlay* ship_exec_play(){return &inventory;}
static daShip_c projectile;
static Angle launchAngle;
static daShip_c* spawn(Angle* a){++attempts; launchAngle=*a; return failSpawn?nullptr:&projectile;}
#define PSMTXMultVec(...) ((void)0)
#define ShipExec_makeBombParameter(...) 0
#define ShipExec_fastCreate(type,prm,pos,room,angle,...) spawn(angle)
#define ShipExec_forceCameraLockOn(...) (++locks)
#define ShipExec_setBombNoGravityTime(b,n) assert(n==8)
#define ship60_markAnm(...) ((void)0)
#include "ship.inc"
Ship60Start s_ship60MovePitch;

static void step(daShip_c& a,bool first,int order=0) {
    boat=&a;
    ++wwhd_t60_step_counter;
    a.start=a.current.pos;
    if(first) {++ship_counter; t60Pos0X=a.start.x; t60Pos0Z=a.start.z;}
    wwhd_t60_first=first;
    wwhd_t60_tick30=!first;
    if(order<0) forkWindChase(3,4,.35f,.1f,1,.001f);
    if(a.mCurMode==MODE_STEER_MOVE_e) a.procSteerMove();
    else a.procPaddleMove();
    assert(t60::dt()==.5f);
    a.move();
    if(order>0) forkWindChase(3,4,.35f,.1f,1,.001f);
}
static void check(double actual,double expected,double tolerance=0) {
    if(!(std::abs(actual-expected)<=tolerance)){
        std::fprintf(stderr,"step %u got %.12g expected %.12g (+/- %.6g)\n",
            wwhd_t60_step_counter,actual,expected,tolerance);
        std::exit(1);
    }
}
// Independent original-frame recurrence. The engine's trig table has
// 8192 entries. Quantize both axes before summing in sea coordinates.
static float chase(float v,float goal,float max,float min){
    float d=goal-v;
    const float amt=std::min(std::abs(d),std::clamp(std::abs(d)*.1f,min,max));
    return v+std::copysign(amt,d);
}
static float sailTarget(short yaw){
    int angle=std::abs(int(yaw));
    if(angle<16384) return 55.f*(1.f-angle/65536.f);
    if(angle<=24576) return 55.f*std::fma(float(angle-16384),-5.493164e-05f,.75f);
    return 55.f*std::max(0.f,std::fma(float(angle-24576),-.00032967035f,.3f));
}
static void route(bool paddle,int side,int breeze=0) {
    daShip_c a;
    a.mCurMode=paddle?2:1;
    trigger=1;
    const int deflection=breeze?3584:8192;
    a.mStickMVal=std::abs(side)*deflection/8192.f;
    a.mStickMAng=side*16384;
    float x=-325000,z=393000,v=0;
    a.current.pos={x,0,z};
    short yaw=0,tiller=0;
    double distance=0,reference=0;
    for(int n=0;n<(breeze?1800:400);n++){
        // Controlled wind samples, independent of the boat. Aim half an
        // angle unit into each atan2 truncation bin to avoid edge ambiguity.
        const short direction=breeze==2?short(17+n*127):0;
        const double angle=(direction+(direction<0?-.5:.5))*rad;
        if(breeze==2) windDir={float(std::sin(angle)),0,float(std::cos(angle))};
        wind=breeze==2?float(.23+.15*std::sin(n*.037)):breeze?.23f:.5f;
        const auto oldYaw=yaw,oldTiller=tiller;
        const float oldV=v;
        int d=-deflection*side-tiller;
        tiller+=(d<0?-1:1)*std::min(std::abs(d),std::clamp(std::abs(d)/4,256,700));
        float rate=std::min(3.6f,4.f-std::abs(v)/100.f*3.f);
        int turn=int(-rate*(tiller>>6));
        yaw+=turn;
        float target=paddle?20.f:sailTarget(short(yaw-direction))*(2.f*wind);
        if(!paddle && target>0) v=chase(v,target,2,.1f);
        else v=chase(v,target,v>=target?.1f:.4f,.015f);
        const float vx=v*float(std::sin((yaw&~7)*rad)), vz=v*cM_scos(yaw);
        const float ux=oldV*float(std::sin((oldYaw&~7)*rad)), uz=oldV*cM_scos(oldYaw);
        step(a,true);
        check(a.mTillerAngle,oldTiller+(tiller-oldTiller)/2);
        check(a.shape_angle.y,short(oldYaw+turn/2));
        check(a.speedF,(oldV+v)*.5f);
        // Half a native tick of v(t)=u+(v-u)t, with the velocity-first
        // displacement correction. Round once at the same f32 origin.
        check(a.current.pos.x,x+(.5f*ux+.375f*(vx-ux)));
        check(a.current.pos.z,z+(.5f*uz+.375f*(vz-uz)));
        step(a,false);
        x+=vx; z+=vz;
        check(a.mTillerAngle,tiller); check(a.shape_angle.y,yaw);
        check(a.speedF,v); check(a.speed.x,vx); check(a.speed.z,vz);
        check(a.current.pos.x,x); check(a.current.pos.z,z);
        distance+=a.speedF; reference+=v;
    }
    check(distance,reference);
    wind=.5f; windDir={0,0,1};
}
static void crossings(){
    daShip_c a;
    a.mCurMode=2;
    trigger=0;
    step(a,true);
    trigger=1;
    step(a,false);
    check(a.speedF,.2f); check(a.current.pos.z,.15f);
    a.mStickMVal=1; a.mStickMAng=16384;
    step(a,true);
    check(a.mTillerAngle,-350);
    a.mStickMAng=-16384;
    step(a,false);
    check(a.mTillerAngle,0);
    check(a.shape_angle.y,11); // +39/2 then -18/2, fractional yaw carried
    daShip_c b;
    step(b,true);
    check(b.speedF,1);
    wind=0;
    step(b,false);
    check(b.speedF,.95f);
    check(b.current.pos.z,1.2125f);
    wind=.5f;
    daShip_c c;
    c.speedF=40;
    step(c,true);
    c.current.pos.z=12; // wall correction between movement samples
    obstacle=true;
    step(c,false);
    check(c.speedF,40.2125f);
    check(c.current.pos.z,12.f+(.5f*40.75f-.375f*1.075f));
    obstacle=false;
    daShip_c d;
    d.speedF=40;
    step(d,true);
    swift=true;
    step(d,false);
    check(d.speedF,100.f*1.2f-1.f);
    check(sounds,1);
    step(d,true); step(d,false);
    check(sounds,1);
    swift=false;

    daShip_c e;
    e.mCurMode=2;
    e.mWaveAngleX=4096;
    trigger=0;
    step(e,true);
    trigger=1;
    step(e,false);
    check(e.current.pos.y,-.15f*cM_ssin(4096));
    check(e.current.pos.z,.375f*(.4f*cM_scos(4096)));
    daShip_c f;
    f.mCurMode=2;
    f.speedF=20;
    step(f,true);
    brake=true;
    step(f,false);
    check(f.speedF,19.5f);
    check(f.current.pos.z,19.625f);
    brake=false;

    // An external change of velocity must invalidate the unfinished chase.
    daShip_c g;
    step(g,true);
    g.speedF=50;
    step(g,false);
    check(g.speedF,50.25f);
    check(g.current.pos.z,.75f+25.f+.1875f);

    // Change pressure only on the closing step with a held partial turn.
    // The new force owns half an interval and cannot replace the first.
    daShip_c h;
    h.speedF=24;
    h.mStickMVal=.5f;
    h.mStickMAng=16384;
    wind=.25f;
    step(h,true);
    const float midV=(24.f+chase(24.f,sailTarget(36)*.5f,2,.1f))*.5f;
    check(h.speedF,midV);
    check(h.shape_angle.y,18);
    wind=.125f;
    step(h,false);
    check(h.speedF,(midV+chase(midV,sailTarget(36)*.25f,2,.1f))*.5f);
    check(h.shape_angle.y,36);
    wind=.5f;
}
static void arc(bool late,bool turning){
    daShip_c a;
    a.speedF=a.mFwdVel=36;
    const float initial=turning?55.f:22.f;
    wind=initial/110.f;
    launches=apex=0;
    const float pressSpeed=late?(36.f+chase(36.f,initial,2,.1f))*.5f:36.f;
    const int turn=turning?int((4.f-pressSpeed/100.f*3.f)*11):0;
    if(late) step(a,true);
    const float vy=std::min(initial,40.f);
    const int heading=late?turn/2:turn;
    const float goal=turning?sailTarget(heading):initial;
    const float end=chase(late&&turning?pressSpeed:36.f,goal,2,.1f);
    const float launchV=late&&turning?(pressSpeed+end)*.5f:end;
    const float launchX=launchV*float(std::sin((heading&~7)*rad));
    const float launchZ=launchV*float(std::cos((heading&~7)*rad));
    float x=0,z=0;
    if(late && turning){
        x=.375f*(end*float(std::sin((turn&~7)*rad)));
        const float firstMove=18.f+.375f*(chase(36.f,55.f,2,.1f)-36.f);
        z=firstMove+(.125f*pressSpeed+.375f*(end*float(std::cos((turn&~7)*rad))));
    } else if(late) z=end;
    for(int k=1;k<=int(vy*1.6)-2;k++){
        jump=k<=2; // even a second trigger while airborne cannot relaunch
        a.mStickMVal=turning; a.mStickMAng=16384;
        step(a,((k&1)!=0)!=late);
        double t=.5*k;
        check(a.current.pos.y,vy*t-1.25*t*(t+1));
        check(a.speed.y,vy-2.5*t);
        check(launches,1); check(apex,t>=vy/2.5);
        check(a.shape_angle.y,k==1 || late ? turn/2 : turn);
        if(k==1 && !late){
            check(a.speedF,(36.f+end)*.5f);
            check(a.current.pos.x,.375f*launchX);
            check(a.current.pos.z,4.5f+.375f*launchZ);
        } else {
            check(a.speedF,launchV);
            if((k&1)==int(late)){
                if(k>1){x+=launchX; z+=launchZ;}
                check(a.current.pos.x,x); check(a.current.pos.z,z);
            }
        }
    }
    jump=false;
    wind=.5f;
}
// The ship can see either side of the wind actor. A continuous ramp is
// one physical command, even when its two samples have different values.
static void ramp(int order){
    daShip_c a;
    a.speedF=22;
    float v=22,w=.2f,z=0;
    wind=w;
    for(int i=0;i<80;++i) {
        const float next=chase(w,.35f,1,.001f);
        const float target=110*(order<0?next:w);
        v=chase(v,target,2,.1f);
        z+=v;
        step(a,true,order);
        if(w!=next) assert(wind>w && wind<=next);
        step(a,false,order);
        check(wind,next);
        check(a.speedF,v);
        check(a.current.pos.z,z);
        w=next;
    }
    wind=.5f;
}
// A fully deflected helm at speed 40 turns trunc(128 * 2.8) = 358.
// Exactly 1/16 revolution still selects north. One unit beyond selects
// north-east. Put the crossing strictly in the second half in either direction.
static void swiftBoundary(bool late,int side,bool cross,bool enabled,bool press,bool follow=false){
    automatic=follow;
    autoWrites=0;
    daShip_c a;
    const int endYaw=4096+int(cross==(side>0));
    const int startYaw=endYaw-side*358;
    a.current.angle.y=a.shape_angle.y=startYaw;
    a.mStickMVal=1;
    a.mStickMAng=side*16384;
    a.mTillerAngle=-side*8192;
    a.speedF=a.mFwdVel=40;
    a.mSwiftSailActive=swift=enabled;
    wind=.5f;
    windDir={0,0,1};
    weather={};
    // A plain sail leaves the existing north command alone. For Swift,
    // start with a distinct sector so an omitted write cannot pass.
    saveWind={0,u16(enabled?0x6000:0x4000)};
    weather.mWind.mTactWindAngleY=saveWind.mWindY;
    weather.mWind.mTactWindAngleFlags=1;
    launches=sounds=0;
    wwhd_t60_step_counter+=2;
    for(int k=0;k<2;k++){
        jump=press && k==int(late);
        step(a,k==0);
        const int yaw=startYaw+side*179*(k+1);
        const bool flying=press && k>=int(late);
        hybridCheck("swift-wind",a.shape_angle.y==yaw && a.current.angle.y==yaw &&
            a.checkStateFlg(daSFLG_FLY_e)==flying && launches==int(flying) && !sounds,
            "late=%d side=%d cross=%d swift=%d press=%d half=%d yaw=%d expected=%d launches=%d sounds=%d",
            late,side,cross,enabled,press,k+1,a.shape_angle.y,yaw,launches,sounds);
    }
    jump=false;
    const int command=(enabled || follow) && endYaw>4096 ? 0x2000 : 0x4000;
    const int expectedWrites=follow && !enabled ? 1+int(!press || late || cross) : 0;
    hybridCheck("swift-wind",autoWrites==expectedWrites,
        "auto=%d late=%d side=%d cross=%d swift=%d press=%d writes=%d expected=%d",
        follow,late,side,cross,enabled,press,autoWrites,expectedWrites);
    const auto& w=weather.mWind;
    hybridCheck("swift-wind",saveWind.mWindX==0 && saveWind.mWindY==command &&
        w.mTactWindAngleX==0 && w.mTactWindAngleY==command && (w.mTactWindAngleFlags&1) &&
        dKyw_get_tactwind_dir()==int(enabled || follow),
        "late=%d side=%d cross=%d swift=%d press=%d yaw=%d saved=(%d,%d) tact=(%d,%d) flags=%x expected=(0,%d)",
        late,side,cross,enabled,press,endYaw,saveWind.mWindX,saveWind.mWindY,
        w.mTactWindAngleX,w.mTactWindAngleY,w.mTactWindAngleFlags,command);
    // Read the completed command over the next weather interval. Starting
    // at north, both diagonal components hit the .01 per-tick chase limit.
    for(int k=1;k<=2;k++){
        step(a,k==1);
        consumeWind();
        const float change=command==0x2000 ? .005f*k : 0;
        hybridCheck("swift-wind",windDir.x==change && windDir.z==1-change &&
            saveWind.mWindY==command && launches==int(press) && (!press || a.shape_angle.y==endYaw),
            "late=%d side=%d cross=%d swift=%d press=%d weather half=%d saved=%d wind=(%.9g,%.9g) expected=(%.9g,%.9g)",
            late,side,cross,enabled,press,k,saveWind.mWindY,windDir.x,windDir.z,change,1-change);
    }
    // A different writer in flight must not be overwritten by another
    // launch completion. The new diagonal command turns back toward -X.
    if(press){
        const cXyz before=windDir;
        dKyw_tact_wind_set(0,0x6000);
        step(a,true);
        consumeWind();
        hybridCheck("swift-wind",saveWind.mWindY==0x6000 && w.mTactWindAngleY==0x6000 &&
            !dKyw_get_tactwind_dir() && windDir.x==before.x-.005f && windDir.z==before.z-.005f,
            "late=%d side=%d cross=%d swift=%d airborne override saved=%d tact=%d wind=(%.9g,%.9g)",
            late,side,cross,enabled,saveWind.mWindY,w.mTactWindAngleY,windDir.x,windDir.z);
    }
}
static void cannonStep(daShip_c& a,bool first,int edge) {
    boat=&a;
    ++wwhd_t60_step_counter;
    if(first) ++ship_counter;
    wwhd_t60_first=first;
    wwhd_t60_tick30=!first;
    fireEdge=edge;
    const BOOL ran=a.procCannon();
    assert(ran);
    a.cannonSpawn();
}
static void cannonTests(){
    for(bool late:{false,true}) for(int button:{1,2,4,8}) for(bool dry:{false,true}) {
        daShip_c a;
        a.mCurMode=MODE_CANNON_e;
        a.procCannon_init();
        equipped=button==1?0:button==2?1:button==4?2:-1;
        attempts=fired=locks=empty=inventory.mItemBombNumCount=0;
        ammo=dry?0:3;
        if(late) cannonStep(a,true,0);
        for(int t=0;t<=61;++t){
            const bool first=(t%2)==late;
            if(t==15) wwhd_t60_step_counter+=2; // frozen pair without actor turns
            // Independent edges immediately before and exactly at expiry.
            if(t==60) ammo=3;
            const int edge=t==0||t==60 ? button : t==59 ? (button==8?1:8) : 0;
            if(t==59 && button==8) equipped=0;
            cannonStep(a,first,edge);
            const int shots=int(!dry) + (t>=60);
            const int age=t%60;
            const int timer=59-age;
            hybridCheck("cannon-fire",2*a.mProcVar0+a.mProcVar1==timer && attempts==shots &&
                locks==shots && fired==shots && empty==dry && inventory.mItemBombNumCount==-shots,
                "late=%d button=%d dry=%d t=%d timer=%d expected=%d attempts=%d shots=%d",
                late,button,dry,t,2*a.mProcVar0+a.mProcVar1,timer,attempts,shots);
        }
    }
    for(bool late:{false,true}) for(int reject=0;reject<5;++reject){
        daShip_c a;
        a.mCurMode=MODE_CANNON_e;
        a.procCannon_init();
        attempts=0;
        if(late) cannonStep(a,true,0);
        equipped=reject==0?1:0;
        status=reject==1?0:0x3f;
        eventActive=reject==2; ride=reject!=3; leaveCannon=reject==4;
        cannonStep(a,!late,1);
        eventActive=leaveCannon=false; ride=true; status=0x3f; equipped=0;
        cannonStep(a,late,0);
        hybridCheck("cannon-gate",!attempts && !a.mProcVar0,"late=%d reject=%d",late,reject);
    }
    for(bool late:{false,true}){
        daShip_c a;
        a.mCurMode=MODE_CANNON_e;
        a.procCannon_init();
        attempts=0;
        if(late) cannonStep(a,true,0);
        cannonStep(a,!late,1);
        // One event-owned step interrupts reload and shifts the ready phase.
        eventActive=true;
        cannonStep(a,late,8);
        eventActive=false;
        for(int i=1;i<=62;++i) cannonStep(a,(i%2)!=late,i==59?1:0);
        hybridCheck("cannon-gate",attempts==1 && !a.mProcVar0,
            "late=%d early or buffered shot after event",late);
        cannonStep(a,!late,8);
        cannonStep(a,late,0);
        hybridCheck("cannon-gate",attempts==2,"late=%d lost fresh edge after event",late);
    }
    for(bool late:{false,true}) for(bool lock:{false,true}){
        daShip_c a;
        a.mCurMode=MODE_CANNON_e;
        a.procCannon_init();
        a.mStickMVal=1;
        a.mStickMAng=0x4000;
        rlock=lock;
        attempts=0;
        cannonStep(a,true,late?0:1);
        const int firstHull=a.shape_angle.y;
        const bool firstFired=attempts==int(!late);
        cannonStep(a,false,late?1:0);
        const int hullAtFire=late ? int(a.shape_angle.y) : firstHull;
        const int yaw=lock?0:384;
        hybridCheck("cannon-aim",attempts==1 && a.mCannonAngleY==yaw &&
            firstFired && launchAngle.y==hullAtFire+(late ? yaw : yaw/2) && launchAngle.x==-0x1000 &&
            a.checkStateFlg(daSFLG_SHOOT_CANNON_e),"late=%d lock=%d yaw=%d",late,lock,launchAngle.y);
    }
    rlock=false;
    daShip_c a;
    a.mCurMode=MODE_CANNON_e;
    a.procCannon_init();
    attempts=fired=locks=inventory.mItemBombNumCount=0;
    failSpawn=true;
    cannonStep(a,true,1|8);
    cannonStep(a,false,1);
    failSpawn=false;
    cannonStep(a,true,0);
    cannonStep(a,false,0);
    hybridCheck("cannon-gate",attempts==1 && !fired && !locks &&
        !inventory.mItemBombNumCount && a.mProcVar0==28,"failed spawn retried or charged");
    a.procCannon_init();
    cannonStep(a,true,0);
    cannonStep(a,false,1);
    hybridCheck("cannon-gate",attempts==2 && fired==1 && locks==1,"re-entry");
    // Re-enter immediately after a closing shot. No previous reload debt.
    a.procCannon_init();
    cannonStep(a,true,1);
    cannonStep(a,false,0);
    hybridCheck("cannon-gate",attempts==3 && fired==2 && locks==2,"stale half after re-entry");
    a.procCannon_init();
    cannonStep(a,true,0);
    cannonStep(a,false,1);
    wwhd_t60_steps=1; wwhd_t60_dt=1;
    cannonStep(a,false,0);
    wwhd_t60_steps=2; wwhd_t60_dt=.5f;
    cannonStep(a,true,0);
    hybridCheck("cannon-gate",attempts==4 && a.mProcVar0==28 && !a.mProcVar1,"stale half after full step");
    // Legacy True keeps first-step input and stock consumes a full step.
    mode=0;
    a.procCannon_init();
    attempts=0;
    cannonStep(a,true,0);
    cannonStep(a,false,1);
    assert(!attempts && !a.mProcVar0);
    cannonStep(a,true,1);
    cannonStep(a,false,0);
    assert(attempts==1 && a.mProcVar0==29 && !a.mProcVar1);
    wwhd_t60_steps=1; wwhd_t60_dt=1;
    a.procCannon_init();
    cannonStep(a,false,1);
    assert(attempts==2 && a.mProcVar0==29);
    wwhd_t60_steps=2; wwhd_t60_dt=.5f; mode=1;
    sounds=0;
}
int main(){
    cannonTests();
    ramp(-1);
    ramp(1);
    for(int side:{0,1,-1}) for(bool paddle:{false,true}) route(paddle,side);
    for(int side:{1,-1}) for(int breeze:{1,2}) route(false,side,breeze);
    crossings();
    for(bool late:{false,true}) for(bool turning:{false,true}) arc(late,turning);
    daShip_c a;
    a.speedF=a.mFwdVel=30;
    jump=true; launches=0;
    step(a,true);
    check(launches,0);
    step(a,false);
    check(launches,1);
    daShip_c b;
    b.speedF=b.mFwdVel=42;
    wind=.15f; launches=0;
    step(b,true); step(b,false);
    check(launches,0);
    mode=0;
    check(sailing::begin(&b)==nullptr,1);
    mode=1; wwhd_t60_dt=1;
    check(sailing::begin(&b)==nullptr,1);
    wwhd_t60_dt=.5f;
    for(int i=0;i<8192;++i){
        auto& e=weatherSinCosTable.mEntries[i];
        e.sine.value=cM_ssin(i*8);
        e.cosine.value=cM_scos(i*8);
    }
    for(bool late:{false,true}) for(int side:{1,-1}){
        swiftBoundary(late,side,true,true,true);
        swiftBoundary(late,side,false,true,true);
        swiftBoundary(late,side,true,false,true);
        swiftBoundary(late,side,true,true,false);
        swiftBoundary(late,side,true,false,true,true);
        swiftBoundary(late,side,false,false,true,true);
        swiftBoundary(late,side,true,false,false,true);
        swiftBoundary(late,side,true,true,true,true);
    }
    return hybridResults();
}
