// Production actor bodies in guest memory. The model and BG consumers see
// the same matrix, and the hull sees an independently prescribed wave field.
#include "d/actor/d_a_ship.h"
#include "d/actor/d_a_ship_t60.h"
#include "d/actor/d_a_obj_tide.h"
#include "d/actor/d_a_obj_tide_t60.h"
#include "d/actor/fork_surface.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"water line %d: %s\n",__LINE__,#x); std::exit(1); } } while(0)

float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
unsigned owner=1, ship_counter, g_ship60YExactStep=~0u;
extern "C" unsigned wwhd_fork_hybrid(){return owner;}
extern "C" unsigned wwhd_fork_passengers(unsigned,unsigned){return 0;}
extern "C" void wwhd_t60py_swap_begin(){}
extern "C" void wwhd_t60py_swap_end(){}
extern "C" void wwhd_t60_whole_picture(u32){}
extern "C" void wwhd_t60_latch_set(u32,u32){}
extern "C" int wwhd_t60_latch_pending(u32,u32){return 0;}
extern "C" int wwhd_t60_pic_on(){return 0;}
extern "C" void wwhd_t60_pic_record(u32,const void*,int,const float*,
    void (*)(u32,const void*,const float*,int), void (*)(u32,const void*,float*)){CHECK(false);}
extern "C" int wwhd_t60_flatch_read(u32,u32,void*){return 0;}
extern "C" void ppc_trap(Cpu*, u32){CHECK(false);}
static void step(int i, unsigned mode=1, int n=2) {
    owner=mode;
    if(mode!=2) ++wwhd_t60_step_counter;
    wwhd_t60_steps=n;
    wwhd_t60_stepk=i%n+1;
    wwhd_t60_tick30=wwhd_t60_stepk==unsigned(n);
    wwhd_t60_first=wwhd_t60_stepk==1;
    if(wwhd_t60_first && mode!=2) *gabi::at<be<u32>>(0x101FF558)=++ship_counter;
    t60_set_dt(1.f/n);
}

namespace motion {
using namespace gabi;
constexpr float zeroValueHD=0;
struct ActorManagerSinCos {be<f32> sin,cos;};
static auto& sincosTable=*at<ActorManagerSinCos>(0x10030000);
template<class T> static T* actorMngView(u32 p){return at<T>(p);}
static auto actorMngActor(u32 p){return at<fopAc_ac_c>(p);}
#include "motion.inc"
}

namespace gabi {
static u32 nextGuest=0x10050000;
template<class T> struct Scratch {
    T* p=at<T>(nextGuest);
    Scratch(){nextGuest+=64;}
    ~Scratch(){nextGuest-=64;}
    T* get(){return p;}
    T* operator->(){return p;}
};
}
struct Stack {
    static Mtx34* get(){return gabi::at<Mtx34>(0x10020000);}
    static void transS(float x,float y,float z) {
        get()->m[0][3]=x; get()->m[1][3]=y; get()->m[2][3]=z;
    }
};
static void translate(Mtx34* m,cXyz* v,cXyz* out){
    out->set(m->m[0][3]+v->x,m->m[1][3]+v->y,m->m[2][3]+v->z);
}
static void subtract(cXyz* a,cXyz* out,cXyz* b){out->set(a->x-b->x,a->y-b->y,a->z-b->z);}
static float length(cXyz* v){return std::hypot((float)v->x,(float)v->z);}
static constexpr double angleUnit=3.141592653589793/32768.;
static float sine(s16 phase){return std::sin(phase*angleUnit);}
static int draws, samples;
static bool inSea=true;
static float sea, slope, crossSlope;
static float height(float x,float z){++samples; return sea+slope*z+crossSlope*x;}
static Ship60Carry s_ship60WaveSpeedZ,s_ship60WaveZ,s_ship60WaveSpeedX,s_ship60WaveX,
    s_ship60SwayWaveX,s_ship60SwayWaveZ,s_ship60SwayY,s_ship60SwayX,s_ship60SwayZ;
static Ship60Start s_ship60SwayStartY,s_ship60SwayStartX,s_ship60SwayStartZ;
static Ship60Wave s_ship60Wave;
static Ship60Float s_ship60Float;
static Ship60Once s_ship60Impact;
static cXyz* hullPoint(int i,float x,float y,float z){
    auto* v=gabi::at<cXyz>(0x10031000+16*i);
    v->set(x,y,z); return v;
}
enum {frontGuard,backGuard,leftGuard,rightGuard};
#define ship_initVec(g,v,x,y,z) hullPoint(g,x,y,z)
#define mDoMtx_stack_c Stack
#define mDoMtx_now Stack::get
#define mDoMtx_ZXYrotM(...) ((void)0)
#define PSMTXMultVec translate
#define cXyz_mi subtract
#define cXyz_abs length
#define cM_atan2s(y,x) s16(std::atan2(double(y),double(x))/angleUnit)
#define cM_ssin sine
#define cM_rndF(x) (++draws,(x)*.5f)
#define daSea_ChkArea(x,z) inSea
#define daSea_calcWave height
#define dComIfGp_getLinkPlayer() ((fopAc_ac_c*)nullptr)
#define cLib_addCalc motion::cLib_addCalc
#define cLib_addCalcAngleS(p,...) (*(p)=ship60_waveDamp(*(p)))
#define Local Scratch
#include "hull.inc"
#undef Local
#undef cLib_addCalc
static Hull* hull=gabi::at<Hull>(0x10000000);

using Tide=daObjTide::Act_c;
static auto& tideTemporaryMatrix=*gabi::at<Mtx34>(0x10020100);
static auto* tideSave=gabi::at<tideHD::SaveBlock>(0x10060000);
static auto* data=gabi::at<daObjTide::Attr_c>(0x10021000);
static auto* tide=gabi::at<Tide>(0x10010000);
static float tideWaterLevel;
static u32 tideWaterState;
static bool switched;
static int sounds, plays, updates, deletes;
static daObjTide::Attr_c* attr(Tide*){return data;}
static void tideRotateZXY(Mtx34*,int,int,int){}
static void tideCopyMatrix(Mtx34* a,Mtx34* b){*b=*a; ++updates;}
namespace animation {
constexpr float l_frameEpsilon=.001f;
double J3DFrameCtrl_fmod(double a,double b){return std::fmod(a,b);}
namespace j3d_t60 {
float advance(u32,float,float){CHECK(false);}
void note(u32,float,float){CHECK(false);}
}
struct J3DFrameCtrl : ::J3DFrameCtrl {void update();};
#include "animation.inc"
}
static int tidePlayAnimation(void* a){
    ++plays;
    CHECK(t60::dt()==1.f);
    auto* fc=static_cast<animation::J3DFrameCtrl*>(a);
    fc->update();
    return fc->checkState(J3DFrameCtrl::STATE_STOP_E) || fc->mRate==0;
}
BOOL Tide::gmtw_demo_up_start(){return 0;}
static int particles, registrations;
#define tideGetGameInfo() gabi::at<dComIfG_inf_c>(0x10070000)
#define tideSetParticle(p,...) ((void)(p),++particles)
#define tideRegisterBackground(...) (++registrations)
#define tideCheckFrame(...) false
static void tideStartSound(int){++sounds;}
static void tideDeleteActor(Tide*){++deletes;}
static u32 tidePrmAbstract(Tide*,int,int){return 1;}
static int tideIsSwitch(void*,u32,int){return switched;}
static int tideIsTmpBit(void*,int){return 1;}
static void tideAddCalc(be<float>* v,float aim,float scale,float max,float min) {
    motion::cLib_addCalc(v,aim,scale,max,min);
}
void Tide::se_set_gmtw(){if(std::abs(home.pos.y+2923.5f-current.pos.y)<.01f) ++sounds;}
struct Mode { void (Tide::*run)(); };
static Mode tideModeProc[]={{&Tide::mode_norm},{nullptr},{&Tide::mode_gmtw},{&Tide::mode_gmtw_demo}};
#include "tide.inc"
static float publish() {
    auto* out=gabi::at<be<u32>>(0x10022000);
    CHECK(tide->Execute(out)==1);
    if (*out!=gabi::ea(&tide->mBgMtx)) tide->mBgMtx=*gabi::at<Mtx34>(*out);
    return tide->mBgMtx.m[1][3];
}

static void tides() {
    tide->mModel1=gabi::at<J3DModel>(0x10028000);
    tide->mBgRegistered=1;
    tide->home.pos.y=500;
    data->mLevelHeight=-460;
    tideWaterState=tideHD::STATE_1;
    tide->mTimer=40;
    for(int i=0;i<64;i++){
        step(i);
        tideWaterLevel=(i+1)/64.f;
        const float expected=40+460*(i+1)/64.f;
        CHECK(publish()==expected);
        CHECK(tide->eyePos.y==expected && tide->current.pos.y==expected);
        CHECK(J3DModel_getBaseTRMtx(tide->mModel1.get())->m[1][3]==expected);
        CHECK(tide->mTimer==40-(i+1)/2 && updates==i+1);
        CHECK(sounds==std::min(31,(i+1)/2));
    }
    step(0,2);
    tideWaterLevel=0;
    CHECK(publish()==500 && updates==64);
    step(0,0);
    CHECK(publish()==500 && updates==64);
    step(1,0);
    CHECK(publish()==40 && updates==65);

    // Gmtw starts 100 above home. Even with equal min/max the native
    // tie break gives 1.001 until the proportional zone at the top.
    tide->mMode=Tide::MODE_GMTW;
    tide->mBck1=gabi::at<mDoExt_bckAnm>(0x10024000);
    tide->mBck1->mFrameCtrl.mEnd=299;
    tide->current.pos.y=600;
    tide->mRescueTimer=4000;
    switched=true;
    data->mMoveScale=.01f;
    data->mMoveSpeedMax=data->mMoveSpeedMin=1;
    data->mMoveAccel=.01f;
    float from=600, to=600;
    sounds=0;
    int completed=0;
    for(int i=0;i<5700;i++){
        step(i);
        if(i%2==0){
            from=to;
            to=std::min(3423.5f,from+std::clamp((3423.5f-from)*.01f,1.f,1.001f));
        } else if(to==3423.5f) ++completed;
        CHECK(publish()==(i%2 ? to : (from+to)*.5f));
        CHECK(sounds==completed && plays==(i+1)/2 && deletes==0);
        CHECK(tide->mRescueTimer==4000-(i+1)/2);
        CHECK(t60::dt()==.5f);
    }
    CHECK(completed>0 && tide->mMoveSpeed==0);
    step(0);
    tide->current.pos.y=1612;
    CHECK(publish()>1612);
    switched=false;
    step(1);
    CHECK(publish()==3423.5f); // switch release supersedes the half move

    // Switch comes on only at close. A stationary first half can't
    // bank travel. A reversed chase must cancel the distance just spent.
    for (float y : {600.f,1100.f}) {
        switched=false;
        tide->mSwLatched=0;
        tide->current.pos.y=y;
        step(0);
        CHECK(publish()==(y==600 ? y : y-.5005f));
        switched=true;
        step(1);
        CHECK(publish()==(y==600 ? y+.5005f : y));
        CHECK(tide->mSwLatched==1);
    }
    step(0);
    CHECK(publish()==1100.5005f);
    tide->current.pos.y=1500;
    step(1);
    CHECK(publish()==1500.5005f);

    // Registration and particle at 59 only. A playing rescue BCK owns
    // the height until it stops. Paused below end is also stopped.
    tide->mMode=Tide::MODE_GMTW_DEMO;
    tide->mDemoStep=1;
    tide->mTimer=60;
    tide->current.pos.y=500;
    tide->mBgMtx.m[1][3]=500;
    tide->mBgRegistered=0;
    auto& fc=tide->mBck1->mFrameCtrl;
    fc.mFrame=297;
    fc.mRate=1;
    for(int i=0;i<120;i++){
        step(i);
        CHECK(publish()==500);
        CHECK(registrations==(i>0) && particles==(i>0));
        CHECK(tide->mTimer==60-(i+1)/2);
    }
    CHECK(tide->mDemoStep==2);
    step(0); CHECK(publish()==500 && fc.mFrame==297);
    step(1); CHECK(publish()==500 && fc.mFrame==298);
    step(0); CHECK(publish()==500 && fc.mRate==1);
    step(1); CHECK(publish()==501 && fc.mRate==0);
    fc.mFrame=120;
    step(0); CHECK(publish()==501.5f && fc.mFrame==120);
    step(1); CHECK(publish()==502 && fc.mFrame==120);
    tide->mDemoStep=3;
    step(0); CHECK(publish()==502.5f);
    fc.mRate=1;
    step(1); CHECK(publish()==502.5f && fc.mFrame==121);
    fc.mFrame=299;
    fc.mRate=-1;
    step(0); CHECK(publish()==502.5f);
    step(1); CHECK(publish()==502.5f && fc.mFrame==298);
    fc.mFrame=299;
    fc.mRate=1;
    step(0); CHECK(publish()==503);
    step(1); CHECK(publish()==503.5f && fc.mRate==0);
}
static void resetShip() {
    static unsigned id;
    std::memset(static_cast<void*>(hull),0,sizeof(Hull));
    hull->mBsPcId=++id;
    hull->onStateFlg(daSFLG_UNK10_e);
    hull->maxFallSpeed=-100;
    hull->gravity=-2.5f;
    hull->speedF=80;
    hull->mFwdVel=80;
    inSea=true;
    sea=slope=crossSlope=0;
    draws=samples=0;
    ++ship_counter;
    wwhd_t60_step_counter+=3;
}
struct FloatState { float y,v; };
// Independent half of the linear spring. S = (M + sqrt(det M) I) /
// sqrt(trace M + 2 sqrt(det M)) by Cayley-Hamilton. Two increments
// compose as (I+S) delta, so solve directly for the first increment.
static FloatState halfFloat(FloatState p, double water, double rate, double bob) {
    const double a=1-.1*rate, r=std::sqrt(.95*a), d=std::sqrt(.95*(a+1)+2*r);
    const double A=1+(.95*a+r)/d, B=1/d, C=-.0475*a/d, D=1+(.95+r)/d;
    const double dy=(water-p.y)*(1-.95*a)+p.v+bob;
    const double dv=(water-p.y)*.0475*a-.05*p.v;
    return {float(p.y+(D*dy-B*dv)/(A*D-B*C)),float(p.v+(A*dv-C*dy)/(A*D-B*C))};
}
static float maxY,maxV;
static void compare(FloatState expected) {
    float dy=std::abs(hull->current.pos.y-expected.y),dv=std::abs(hull->mFloatSpeedY-expected.v);
    maxY=std::max(maxY,dy);
    maxV=std::max(maxV,dv);
    // The two spring solutions rounded identically on this toolchain.
    // Bound alternate math-library rounding to one adjacent binary32 value.
    CHECK(dy<=std::abs(std::nextafter(expected.y,float(hull->current.pos.y))-expected.y));
    CHECK(dv<=std::abs(std::nextafter(expected.v,float(hull->mFloatSpeedY))-expected.v));
}
static void bobbing(float speed) {
    resetShip();
    hull->current.pos.y=12;
    hull->mFloatSpeedY=-4;
    hull->speedF=speed;
    FloatState p{12,-4};
    float rate=std::min(1.f,speed/100);
    s16 phase=0;
    auto* pitch=gabi::at<be<s16>>(0x10033000);
    auto* roll=gabi::at<be<s16>>(0x10033002);
    for(int i=0;i<600;++i) {
        step(i);
        sea=8*std::sin(.073*(i+1));
        slope=i%2 ? -.0625f : .125f;
        crossSlope=.03125f;
        hull->contact();
        CHECK(hull->mWaterY==sea);
        phase=s16(phase+int(750+rate*250));
        CHECK(hull->mSwayPhaseY==phase);
        const float bob=std::fma(.25f*rate,sine(phase),.6f);
        if(i%2==0) compare(halfFloat(p,sea,rate,bob));
        else {
            // Native order including the speed clamp and minimum damping.
            const float y=std::fma((sea-p.y)*.1f,rate,p.y);
            const float v=std::clamp(std::fma(sea-y,.05f,p.v),-20.f,20.f);
            p.y=std::clamp(y+v+bob,sea-60,sea+40);
            const float loss=std::clamp(std::abs(v)*.05f,.05f,1.f);
            p.v=std::copysign(std::max(0.f,std::abs(v)-loss),v);
            compare(p);
        }
        hull->setWaveAngle(pitch,roll);
        CHECK(*pitch==s16(-std::atan(double(slope))/angleUnit));
        CHECK(*roll==s16(std::atan(double(crossSlope))/angleUnit));
        CHECK(samples==5*(i+1) && draws==3*((i+1)/2));
    }
}
static void jump(int phase) {
    resetShip();
    hull->onStateFlg(daSFLG_FLY_e);
    hull->speed.y=20;
    for(int i=1;i<=30;i++) {
        step(i-1+phase);
        hull->timers();
        motion::fopAcM_posMoveFRegister(gabi::ea(hull),0);
        const double t=i*.5;
        CHECK(hull->current.pos.y==20*t-1.25*t*(t+1));
        CHECK(hull->speed.y==20-2.5*t);
        hull->contact();
        CHECK(samples==i && !draws);
        CHECK(bool(hull->checkStateFlg(daSFLG_FLY_e))==(i<30));
        if(i<30) CHECK(hull->speedF==80 && !hull->mLandTimer);
    }
    CHECK(hull->mFloatSpeedY==-7.5f && hull->speed.y==-15 && hull->speedF==68);
    CHECK(hull->mLandTimer==30 && hull->impact());
    for(int i=1;i<=60;i++){
        step(29+phase+i);
        hull->timers();
        CHECK(hull->mLandTimer==30-i/2);
        hull->contact();
        CHECK(!hull->impact() && hull->speedF==68);
        if(i==1) {
            CHECK(hull->mSwayPhaseY==920 && hull->mSwayPhaseX==804 && hull->mSwayPhaseZ==603);
            compare(halfFloat({0,-7.5f},0,.68f,std::fma(.17f,sine(920),.6f)));
        }
    }
}
static void contacts(int phase) {
    resetShip();
    hull->onStateFlg(daSFLG_FLY_e);
    hull->current.pos.y=10;
    hull->speed.y=-6;
    for (int i=0;i<3;i++){
        step(i+phase);
        hull->timers();
        sea=i==1 ? 10 : i==0 ? std::nextafter(10.f,0.f) : 0;
        hull->contact();
        CHECK(hull->mWaterY==sea);
        if(!i) CHECK(hull->checkStateFlg(daSFLG_FLY_e) && !hull->mLandTimer);
        else CHECK(!hull->checkStateFlg(daSFLG_FLY_e) && hull->mLandTimer==30 && hull->speedF==68);
        if(i==1) CHECK(hull->mFloatSpeedY==-3 && hull->impact());
        if(i==2) CHECK(!hull->impact());
    }
    step(3+phase);
    hull->timers();
    hull->onStateFlg(daSFLG_FLY_e);
    hull->mAcch.m_flags=dBgS_Acch::WATER_HIT;
    hull->mAcch.m_wtr.m_height=20;
    hull->contact();
    CHECK(hull->mWaterY==20 && hull->mWaterFlatY==20 && hull->impact());
    CHECK(hull->mLandTimer==30 && hull->speedF==68*.85f);
    step(4+phase);
    hull->timers();
    hull->mAcch.m_flags=0;
    hull->contact();
    CHECK(hull->mWaterFlatY==-1e9f && hull->mWaterY==0 && hull->mLandTimer==30);
}
static void controls() {
    resetShip();
    hull->onStateFlg(daSFLG_FLY_e);
    hull->current.pos.y=10;
    sea=15;
    step(0,2); hull->contact();
    CHECK(!samples && hull->checkStateFlg(daSFLG_FLY_e));
    step(0,0); hull->contact(); // legacy misses a brief midpoint crest
    CHECK(!samples && hull->checkStateFlg(daSFLG_FLY_e));
    sea=0;
    step(1,0); hull->contact();
    CHECK(samples==1 && hull->checkStateFlg(daSFLG_FLY_e));
    sea=15;
    step(0,0,1); hull->contact();
    CHECK(samples==2 && !hull->checkStateFlg(daSFLG_FLY_e));
    resetShip();
    hull->onStateFlg(daSFLG_FLY_e);
    hull->mCurMode=MODE_START_MODE_WARP_e;
    sea=10;
    step(0); hull->contact();
    CHECK(hull->mWaterY==10 && hull->checkStateFlg(daSFLG_FLY_e) && !hull->mLandTimer);
    hull->mCurMode=MODE_STEER_MOVE_e;
    sea=-10;
    step(1); hull->contact();
    CHECK(hull->mWaterY==-10 && hull->checkStateFlg(daSFLG_FLY_e));
    hull->mAcch.m_flags=dBgS_Acch::WATER_HIT;
    hull->mAcch.m_wtr.m_height=-20;
    sea=-5;
    step(0); hull->contact();
    CHECK(hull->mWaterY==-5 && hull->mWaterFlatY==-20 && hull->checkStateFlg(daSFLG_FLY_e));
    // A visual pass cannot spend recovery time or trigger contact.
    hull->mLandTimer=8;
    step(0,2); hull->timers(); hull->contact();
    CHECK(hull->mLandTimer==8 && samples==3);
}
// Pass the published moving BG height through the flat-water hit, with
// no sea grid. At the next sample the surface has left the hull again.
static void crossing(int phase) {
    resetShip();
    inSea=false;
    tide->mMode=Tide::MODE_NORM;
    tide->mTimer=0;
    tide->home.pos.y=500;
    hull->current.pos.y=270;
    hull->speed.y=-8;
    hull->onStateFlg(daSFLG_FLY_e);
    hull->mAcch.m_flags=dBgS_Acch::WATER_HIT;
    for(int i=0;i<3;i++){
        step(i+phase);
        tideWaterLevel=i==1 ? .5f : .4921875f;
        const float surface=publish();
        CHECK(surface==(i==1 ? 270.f : 266.40625f));
        hull->mAcch.m_wtr.m_height=surface;
        hull->timers();
        hull->contact();
        CHECK(hull->mWaterY==surface && hull->mWaterFlatY==surface);
        CHECK(bool(hull->checkStateFlg(daSFLG_FLY_e))==(i==0));
        if(i==1){
            CHECK(hull->mFloatSpeedY==-4 && hull->speedF==68);
            hull->mFwdVel=-80;
            CHECK(!hull->impact());
            hull->mFwdVel=80;
        }
        CHECK(hull->impact()==(i==1));
        CHECK(!samples);
    }
}
int main(){
    void* base=gabi::at<void>(0x10000000);
    CHECK(VirtualAlloc(base,0x200000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)==base);
    tides();
    controls();
    for(float speed : {0.f,80.f,125.f}) bobbing(speed);
    for (int phase : {0,1}) { jump(phase); contacts(phase); crossing(phase); }
    std::printf("Hybrid water checks passed. Max bob |dy| %.9g |dv| %.9g\n",maxY,maxV);
}
