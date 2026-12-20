// Offline switch actors with host models of ride reports, CC Move and room saves.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <complex>
#include <algorithm>
#include <string_view>
static std::string_view fault;
using u32=uint32_t; using s32=int32_t; using s16=int16_t; using s8=int8_t;
using u8=uint8_t; using u16=uint16_t; using f32=float; using BOOL=int;
template<class T> using be=T;
namespace swpushHD { struct Background; }
template<class T> struct GuestPtr {
    T* value{};
    T* get(){return value;}
    T* operator->(){return value;}
    operator T*(){return value;}
};
template<class T> using gptr=std::conditional_t<std::is_same_v<T,swpushHD::Background>,GuestPtr<T>,T*>;
constexpr int TRUE=1, FALSE=0;
static unsigned owner, serial, frame;
#define CHECK(q) do { if (!(q)) { std::fprintf(stderr,"line %d frame %u: %s\n", __LINE__,frame,#q); std::exit(1); } } while (0)
struct cXyz { float x,y,z; void set(float a,float b,float c){ x=a;y=b;z=c; } void copy(const cXyz& p){*this=p;} };
struct fopAc_ac_c {
    unsigned mBsPcId=++serial, mParameters{}, actor_status{};
    int mProfName{};
    struct { s16 y{}; } shape_angle;
    struct { cXyz pos{}; s8 roomNo=4; } home,current;
    cXyz eyePos{};
    struct { cXyz position{}; } attention_info;
    struct { int mCommand{}; void onCondition(int) {} } eventInfo;
};
static fopAc_ac_c* liveRider;
fopAc_ac_c* fopAcM_SearchByID(unsigned id) {
    return liveRider && liveRider->mBsPcId==id ? liveRider : nullptr;
}
namespace gabi {
template<class T> struct Local { T t{}; T* operator->(){return &t;} T* get(){return &t;} operator T*(){return &t;} };
template<class T> T load(u32);
float fadds_ppc(float a,float b) { return a+b; }
static const void* chainMirror;
static const void* chainDetector;
u32 ea(const void* p) {
    if(p && p==chainMirror) return 0x2200;
    if(p && p==chainDetector) return 0x3300;
    return 0x1000;
}
template<class T> T* at(u32 addr) {
    static T store{};
    if constexpr (std::is_same_v<T,u32>) if (addr==0x101FF558) store=frame;
    return &store;
}
float fnmsubs(float a,float b,float c) { return std::fma(-a,b,c); }
float fmadds(float a,float b,float c) { return std::fma(a,b,c); }
}
#define GABI_GAME_BUILD 1
#include "d/t60_objw.h"
float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
extern "C" unsigned wwhd_fork_hybrid() { return owner; }
int wwhd_t60_test_convert,wwhd_t60_test_unconvert;
extern "C" int wwhd_t60_test_converted(int){return 0;}
extern "C" int wwhd_t60_test_unconverted(int id){return id==wwhd_t60_test_unconvert;}
unsigned heldId=0;
extern "C" int wwhd_t60_held(unsigned id){return heldId && heldId==id;}
extern "C" void wwhd_t60py_swap_begin() {}
extern "C" void wwhd_t60py_swap_end() {}
extern "C" void wwhd_t60_whole_picture(u32) {}
static u32 tags[0xA000];
extern "C" void wwhd_t60_latch_set(u32 key,u32 stamp) { if (key<0xA000) tags[key]=stamp; }
extern "C" int wwhd_t60_latch_pending(u32 key,u32 stamp) { return key<0xA000 && tags[key]==stamp; }
extern "C" int wwhd_t60_pic_on() { return 0; }
extern "C" void wwhd_t60_pic_record(u32,const void*,int,const float*,
    void (*)(u32,const void*,const float*,int), void (*)(u32,const void*,float*)) { CHECK(false); }
void sample(int i,unsigned mode=1,int n=2) {
    owner=mode;
    if (owner!=2) ++wwhd_t60_step_counter;
    wwhd_t60_steps=n;
    wwhd_t60_stepk=i%n+1;
    wwhd_t60_first=wwhd_t60_stepk==1;
    wwhd_t60_tick30=wwhd_t60_stepk==unsigned(n);
    if (wwhd_t60_first && owner!=2) ++frame;
    t60_set_dt(t60_step_dt());
}
struct SwheavyBgW { int moves{}; float y{}; void Move() { ++moves; } };
struct SwheavyPlayer : fopAc_ac_c { unsigned mEquipFlags{}; };
struct dCcD_Tri {
    struct { cXyz mRVec; } mGObjTg{};
    struct { cXyz mNormal; } mTri{};
    fopAc_ac_c* hit{};
    bool ChkTgHit() { return hit; }
    fopAc_ac_c* GetTgHitAc() { return hit; }
    void ClrTgHit() { hit=nullptr; }
};
namespace lampRate {
using f64=double;
constexpr float zeroValueHD=0,l_frameEpsilon=.001f;
float fmuls_ppc(float a,float b){ return a*b; }
float fsubs_ppc(float a,float b){ return a-b; }
using gabi::fadds_ppc;
bool j3d_t60_fcFirstStepRestart(){return t60::first_step();}
bool j3d_t60_fcSameFrame(u32 a,u32 b){return a==b;}
double J3DFrameCtrl_fmod(double a,double b){return std::fmod(a,b);}
struct J3DFrameCtrl {
    enum {EMode_NONE,EMode_RESET,EMode_LOOP,EMode_REVERSE,EMode_LOOP_REVERSE};
    enum {STATE_STOP_E=1,STATE_LOOP_E=2};
    float mFrame=0,mRate=1;
    s16 mStart=0,mEnd=13,mLoop=0;
    u8 mAttribute=EMode_LOOP,mState=0;
    void update();
};
#include "lamp.inc"
}
struct Animation : lampRate::J3DFrameCtrl { int count{}; void play() { ++count; } };
using mDoExt_btkAnm=Animation; using mDoExt_bckAnm=Animation;
struct J3DModel { cXyz pos; auto* getBaseTRMtx(){return &pos;} }; struct dBgW {}; struct Mtx34 {}; struct dCcD_Stts {};
struct request_of_phase_process_class {};
using mDoExt_btpAnm=Animation;
using dBgS_MoveBgActor=fopAc_ac_c;
struct SwflatBrk {}; struct SwflatEmitter {};
struct SwflatContactView : fopAc_ac_c { int mPressed; };
struct dCcD_Cyl {
    struct { float radius; void SetR(float r){radius=r;} void SetC(cXyz*){} void SetH(float){} } mCyl;
    SwflatContactView* hit;
    bool ChkCoHit() { return hit; }
    auto* GetCoHitAc() { return hit; }
};
namespace swpushHD {
struct BackgroundData { int m_v_num=12; };
struct Background { BackgroundData* pm_bgd; cXyz* pm_vtx_tbl; };
struct RideVectors { cXyz point[4]; };
struct PlayerStatus : fopAc_ac_c { unsigned mPlayerStatus{}; };
}
#define WWHD_SIZE(a,b)
#include "layouts.inc"
#include "d/actor/fork_light.h"
#include "d/actor/d_a_obj_swpush_hybrid.h"
#include "d/actor/d_a_obj_swflat_hybrid.h"
#include "d/actor/d_a_obj_swheavy_hybrid.h"
#include "d/actor/d_a_obj_swlight_hybrid.h"

enum { SWHEAVY_PLAYER_PROC=0xA8, fopAcStts_FREEZE_e=0x400, JA_SE_OBJ_FOOT_SW_ON=1,
       JA_SE_OBJ_LIGHT_SW_ON=2, JA_SE_OBJ_LIGHT_SW_SUNSHINE=3 };
struct dSv_info_c {
    bool on, lock;
    int sets, clears, reversals, sounds, loops, registrations;
} room;
bool dComIfGs_isSwitch(int n,int r) { CHECK(r==4 && (n==17 || n==18)); return n==17?room.on:room.lock; }
void dComIfGs_onSwitch(int n,int r) { CHECK(n==17 && r==4); ++room.sets; room.on=true; }
void dComIfGs_offSwitch(int n,int r) { CHECK(n==17 && r==4); ++room.clears; room.on=false; }
void dComIfGs_revSwitch(int n,int r) { CHECK(n==17 && r==4); ++room.reversals; room.on=!room.on; }
int dComIfGp_getReverb(int r) { return r; }
void mDoAud_seStart(int id,cXyz*,int,int) { if (id==3) ++room.loops; else ++room.sounds; }
using daObjSwheavy::Act_c;
static daObjSwheavy::Attr_c params;
void JUT_assert(const char*,u32,const char*) { CHECK(false); }
auto* attr(u32 type) { CHECK(type==0); return &params; }
u32 checkedType(Act_c*,u32 type,const char*,const char*) { return type; }
void Act_c::set_mtx() { mpBgW2->y=current.pos.y+mTopPos; }
struct { void (Act_c::*mProc[4])(); } mode_proc{{&Act_c::mode_upper,&Act_c::mode_u_l,&Act_c::mode_lower,&Act_c::mode_l_u}};
#include "heavy.inc"

enum { MODE_NORM_MOON,MODE_NORM_SUN,MODE_ACTIVE_MOON,MODE_ACTIVE_SUN };
struct DetectLight {
    enum {BOX,CONE};
    int mProcName=3, mEnabled=1, mShape=BOX;
    cXyz mInvMtx{};
} tag;
constexpr int fpcNm_Tag_Light_e=3;
constexpr float boxXMin=-50,boxXMax=50,boxYMin=0,boxYMax=100,boxZMin=-50,boxZMax=50,
    coneLower=0,coneUpper=100,coneRadius=50,zero=0,one=1,coneRatioScale=1.f/15;
bool fopAcM_IsActor(void*) { return true; }
void PSMTXMultVec(cXyz* t,const cXyz* p,cXyz* l) { *l={p->x+t->x,p->y+t->y,p->z+t->z}; }
int daObj_PrmAbstract(DetectLight*,int,int) { return 0; }
float PSVECSquareMag(cXyz* p) { return p->x*p->x+p->y*p->y+p->z*p->z; }
double sqrtDouble(double d) { return std::sqrt(d); }
void* fopAcIt_Judge(void*(*fn)(void*,void*),void* p) { return fn(&tag,p); }
struct dDetectState_c { s32 chk_light(const cXyz*); };
struct PlayerPtr { fopAc_ac_c* p; auto* get(){return p;} };
struct dComIfG_inf_c { struct { dDetectState_c mDetect; PlayerPtr mpPlayerPtr[1]; } play; } game;
auto* dComIfGp_get() { return &game; }
bool swlightDetectLight(dDetectState_c* d,cXyz* p) { return d->chk_light(p); }
u32 fopAcM_GetParam(fopAc_ac_c* a) { return a->mParameters; }
auto* dComIfGs_info() { return &room; }
bool swlightIsSwitch(dSv_info_c*,int n,int r) { return dComIfGs_isSwitch(n,r); }
void swlightOnSwitch(dSv_info_c*,int n,int r) { dComIfGs_onSwitch(n,r); }
void swlightOffSwitch(dSv_info_c*,int n,int r) { dComIfGs_offSwitch(n,r); }
int swlightGetReverb(int r) { return r; }
int dComIfG_Ccsp() { return 0; }
void swlightRegisterTriangle(int,dCcD_Tri*) { ++room.registrations; }
bool swlightChaseF(float* v,float t,float s) { *v=std::clamp(*v+(*v<t?s:-s),0.f,1.f); return *v==t; }
namespace daObjSwlight {
void Act_c::set_mtx() {}
void (Act_c::*mode_proc[4])()={&Act_c::mode_norm_moon,&Act_c::mode_norm_sun,&Act_c::mode_active_moon,&Act_c::mode_active_sun};
}
template<class T> void dComIfG_Ccsp_Set(T*) { ++room.registrations; }
namespace t60c { bool hit(bool b,int,void*){return b;} bool end(){return t60::tick30();} }
namespace daTagLight {
struct Act_c : fopAc_ac_c {
    enum { PRM_SWSAVE_W=8,PRM_SWSAVE_S=16,PRM_SWSAVE2_W=8,PRM_SWSAVE2_S=2,
           PRM_FADETYPE_W=2,PRM_FADETYPE_S=14, Type_Cone=1,Type_Detector=2 };
    int mType=2, mLightOn{}; s16 mLitCount{}; float mAlpha{};
    dCcD_Tri mSph{}; Animation* mpBtk{};
    u32 chk_light(); u8 _execute();
    u8 chk_sw();
};
void* TagLight_detect(){return &game.play.mDetect;}
bool TagLight_detectLight(void*,cXyz* p){return game.play.mDetect.chk_light(p);}
void TagLight_onSwitch(dSv_info_c*,int n,int r){dComIfGs_onSwitch(n,r);}
bool TagLight_checkSwitch(Act_c* a){return a->chk_sw();}
bool scheduled=true;
bool TagLight_checkSchedule(Act_c*){return scheduled;}
float M_alpha_spd[4]{1.f/15,1.f/30,1.f/60,1.f};
static int fades, plays;
void TagLight_chaseAlpha(float* alpha,float goal,float rate){
    ++fades;
    float saved=t60::dt();
    if(fault=="half-lamp") t60_set_dt(.5f);
    lampRate::cLib_chaseF(alpha,goal,rate);
    t60_set_dt(saved);
}
void TagLight_playAnimation(Animation* stage){ ++plays; stage->update(); }
s32 PrmAbstract(Act_c*,u32,u32);
int TagLight_parameter(Act_c* a,int w,int s) { return PrmAbstract(a,w,s); }
int TagLight_isSwitch(dSv_info_c*,int n,int r) { return dComIfGs_isSwitch(n,r); }
}
#include "light.inc"
#include "hybrid_actor_gate.h"
#include "hybrid_environment_modes.h"
#include "hybrid_environment_held.h"
void lampTests(int phase) {
    using namespace daTagLight;
    for(int fade=0;fade<4;++fade) {
        daTagLight::Act_c lamp{};
        Animation btk{};
        lamp.mType=daTagLight::Act_c::Type_Cone;
        lamp.mProfName=0x1d5;
        lamp.mParameters=(17<<16)|(255<<2)|(fade<<14)|1;
        lamp.mpBtk=&btk;
        room={};
        float expected=0;
        int frames=0;
        const int durations[]={15,30,60,1};
        for(int k=0;k<310;++k) {
            sample(k+phase);
            room.on=k<138 || k>=196;
            scheduled=k<44 || k>=61;
            gate::dispatch(lamp);
            bool enabled=room.on && scheduled;
            CHECK(lamp.mLightOn==enabled);
            if(t60::tick30()) {
                ++frames;
                float step=1.f/durations[fade];
                expected=std::clamp(expected+(enabled?step:-step),0.f,1.f);
            }
            CHECK(lamp.mAlpha==expected);
            CHECK(btk.mFrame==frames%13);
        }
        scheduled=true;
    }
}
// A real switch consumer, configured to use switch 17 in both polarities.
bool receiver(bool invert=false) {
    daTagLight::Act_c consumer{};
    consumer.mParameters=invert?(255<<16)|(17<<2):(17<<16)|(255<<2);
    return consumer.chk_sw();
}

void lightTests(int phase) {
    using Lamp=daObjSwlight::Act_c;
    room={};
    Lamp a{};
    a.mType=1;
    a.mParameters=17|(18<<8)|(1<<16);
    a.mode_active_moon_init();
    tag={};
    tag.mShape=DetectLight::CONE;
    tag.mInvMtx={25,50,0}; // radius 25 at half-height
    int i=phase;
    auto step=[&] {
        sample(i++);
        int before=room.registrations;
        a._execute();
        CHECK(room.registrations==before+8);
        sample(i,2);
        a._execute();
        CHECK(room.registrations==before+8);
    };
    for (int k=0;k<39;++k) step();
    CHECK(a.mLightTimer==1 && a.mPower>0 && !room.on);
    tag.mInvMtx.x=25.001f;
    step();
    CHECK(a.mLightTimer==20 && !a.mPower);
    tag.mShape=DetectLight::BOX;
    tag.mInvMtx.x=50.f;
    bool seen=false;
    for (int k=1;k<=99;++k) {
        step();
        CHECK(room.on==(k>=98));
        // 30 rounded float increments, measured worst error < 4e-7.
        double reference=std::clamp((k-38)/60.,0.,1.);
        CHECK(std::abs(a.mPower-reference)<4.2e-7);
        if (t60::tick30()) seen|=receiver();
    }
    CHECK(seen && room.sets==1 && room.sounds==1);
    tag.mEnabled=0;
    room.lock=true;
    for (int k=0;k<12;++k) step();
    CHECK(a.mPower==1.f && room.loops==6+(phase==1));
    room.lock=false;
    for (int k=1;k<=60;++k) {
        step();
        CHECK(room.on==(k<60));
        CHECK(std::abs(a.mPower-(60-k)/60.)<4.2e-7);
    }
    CHECK(room.clears==1 && a.mMode==MODE_ACTIVE_MOON && !receiver() && receiver(true));
    // Collision writes after execute. Repeated triangle hits are one sample.
    fopAc_ac_c source{};
    source.mProfName=0x110;
    if (i%2) step();
    for (int k=1;k<=98;++k) {
        if (k%2) a.mTri[0].hit=a.mTri[7].hit=&source;
        fork60::beam::illuminate(gabi::ea(&a),a.mBsPcId);
        step();
        CHECK(!a.mTri[0].hit && !a.mTri[7].hit);
        CHECK(room.on==(k==98));
    }
    CHECK(room.sounds==2);
    step();
    CHECK(a.mPower<1);
    // A hit delivered by the midpoint Move lasts just one half.
    a.mTri[2].hit=&source;
    fork60::beam::illuminate(gabi::ea(&a),a.mBsPcId);
    step();
    CHECK(a.mPower==1);
    step();
    CHECK(a.mPower<1);
    // A stepped shield's closing hit must not invent another lit half.
    // Link may publish the next pose before the switch reads the first.
    Lamp shield{};
    source.mProfName=0xa8;
    hybridPuzzle::Light clock{};
    sample(1);
    fork60::beam::publish(gabi::ea(&source),source.mBsPcId);
    shield.mTri[3].hit=&source;
    fork60::beam::illuminate(gabi::ea(&shield),shield.mBsPcId);
    sample(0);
    fork60::beam::publish(gabi::ea(&source),source.mBsPcId);
    CHECK(clock.triangles(&shield));
    sample(1);
    CHECK(!clock.triangles(&shield));
    sample(0);
    fork60::beam::illuminate(gabi::ea(&shield),shield.mBsPcId);
    sample(1);
    CHECK(clock.triangles(&shield));
    sample(0);
    CHECK(!clock.triangles(&shield));
    sample(1);
    CHECK(!clock.triangles(&shield));
    source.mProfName=0x110;
    room={};
    Lamp normal{};
    normal.mParameters=17|(255<<8);
    normal.mode_norm_moon_init();
    tag.mEnabled=1;
    for (int k=0;k<98;++k) { sample(i++); normal._execute(); }
    CHECK(room.on && normal.mMode==MODE_NORM_SUN);
    tag.mEnabled=0;
    for (int k=0;k<70;++k) { sample(i++); normal._execute(); }
    CHECK(normal.mPower==1 && room.sets==1);
    room.on=false;
    for (int k=1;k<=60;++k) {
        sample(i++); normal._execute();
        CHECK((normal.mMode==MODE_NORM_MOON)==(k==60));
    }
    CHECK(!room.clears);
    // Reset a reused actor with an outstanding half of a slow beam.
    tag.mEnabled=0;
    sample(0);
    normal.mTri[3].hit=&source;
    normal._execute();
    hybridPuzzle::reset<hybridPuzzle::Light>(&normal);
    sample(1);
    normal._execute();
    CHECK(normal.mLightTimer==20 && !normal.mPower);
    // A real dark half immediately before activation must prevent it.
    room={};
    tag.mEnabled=1;
    for (int k=0;k<97;++k) { sample(i++); normal._execute(); }
    CHECK(!room.on && normal.mPower>.98f);
    tag.mEnabled=0;
    sample(i++); normal._execute();
    CHECK(!room.on && normal.mLightTimer==20 && normal.mPower<.98f);
    tag.mEnabled=1;
    for (int k=0;k<38;++k) { sample(i++); normal._execute(); }
    CHECK(!room.on && normal.mPower<.34f);
}

// Independent solution of the two eigenmodes of the stock recurrence.
float halfValue(float start,double end,double goal) {
    using C=std::complex<double>;
    double d=1.-params.mVSpeedDecay;
    double re=(1.+d-d*params.mVSpring)/2;
    C lambda(re,std::sqrt(d-re*re));
    C weight=(end-goal-std::conj(lambda)*(start-goal))/(lambda-std::conj(lambda));
    return float(goal+2.*(weight*std::sqrt(lambda)).real());
}
struct Rig {
    Act_c a{};
    SwheavyBgW base{}, top{};
    SwheavyPlayer link{};
    int i;
    Rig(int phase):i(phase) {
        room={};
        params={};
        params.mFlags=Act_c::FLAG_REQ_HEAVY;
        params.mVSpring=.18f;
        params.mVSpeedDecay=.23f;
        params.mPushVSpeed0=-.13f;
        params.mTopLowerDelay=4;
        params.mMiniPushDelay=2;
        params.mPushDelay=3;
        a.mParameters=17<<8;
        a.mpBgW1=&base;
        a.mpBgW2=&top;
        a.mCurHFrac=a.mTopAimHFrac=1;
        a.mode_upper_init();
        link.actor_status=fopAcStts_FREEZE_e;
        link.mProfName=0xA8;
        link.mEquipFlags=0x02000000;
        liveRider=&link;
    }
    void step(bool aboard,bool slow=false) {
        sample(i++);
        int before=top.moves;
        if (aboard) {
            if (slow) t60_set_dt(1.f);
            rideCB(nullptr,&a,&link);
            rideCB(nullptr,&a,&link);
            t60_set_dt(.5f);
        }
        a._execute();
        sample(i,2);
        rideCB(nullptr,&a,&link);
        a._execute();
        CHECK(!a.mRiding && top.moves==before+1 && base.moves==top.moves);
        CHECK(top.y==a.mTopPos && a.eyePos.y==a.mBottomPos+35.5f);
    }
};
void plateTests(int phase) {
    for(bool after:{false,true}) for(int cancel=0;cancel<6;++cancel) {
        Rig probe(phase);
        if(after) {
            probe.step(false);
            owner=1;
            t60_set_dt(1);
            rideCB(nullptr,&probe.a,&probe.link);
            probe.step(false);
        } else probe.step(true,true);
        CHECK(probe.a.mPrevRiding && probe.a.mPrevHeavyRiding);
        if(cancel==1 && fault!="stale-boots") probe.link.mEquipFlags=0;
        if(cancel==2) probe.link.current.pos.x=200;
        if(cancel==3) liveRider=nullptr;
        if(cancel==4) ++probe.link.mBsPcId;
        if(cancel==5) probe.link.actor_status=0;
        probe.step(false);
        CHECK(probe.a.mPrevHeavyRiding==(cancel==0));
        CHECK(probe.a.mPushTimer==(cancel==0));
        CHECK(probe.a.mPrevRiding==(cancel<=1));
        probe.step(false);
        CHECK(!probe.a.mPrevRiding && !probe.a.mPushTimer && !room.on);
    }
    Rig r(phase);
    auto& a=r.a;
    float x=1,v=0;
    int mode=0, aimTimer=0;
    float aim=1;
    // Hold 20 ticks, then leave. Native transition tests use incoming x.
    for (int t=1;t<=40;++t) {
        if (t==3) { v=params.mPushVSpeed0; mode=1; aimTimer=4; }
        else if (mode==1 && x<=0) mode=2;
        else if (t==22) { mode=3; aimTimer=1; }
        else if (mode==3 && x>=1) mode=0;
        float goal=mode==0?(t==2?.9f:1.f):mode==3?1.f:0.f;
        if (mode==0) aimTimer=1;
        double dv=(v-(double(x)-goal)*params.mVSpring)*(1.-params.mVSpeedDecay);
        r.step(t<=20);
        CHECK(a.mCurHFrac==halfValue(x,x+dv,goal));
        CHECK(a.mVSpeed==halfValue(v,dv,0));
        v=std::fma(-(x-goal),params.mVSpring,v);
        v=std::fma(-v,params.mVSpeedDecay,v);
        x+=v;
        if (aimTimer>0 && !--aimTimer) aim=goal;
        r.step(t<=20);
        CHECK(a.mCurHFrac==x && a.mVSpeed==v);
        CHECK(a.mMode==unsigned(mode));
        CHECK(a.mTopAimHFrac==aim);
        CHECK(a.mTopPos==std::max((1.f-(mode?aim:x))*-35.5f,std::clamp((1.f-x)*-35.5f,-36.5f,1.f)));
        CHECK(receiver()==(mode==2 || mode==3));
        CHECK(receiver(true)!=room.on);
    }
    CHECK(room.sets==1 && room.clears==1 && room.sounds==1);
    Rig shortRide(phase);
    for (int k=0;k<5;++k) shortRide.step(true);
    for (int k=0;k<24;++k) shortRide.step(false);
    CHECK(!room.on && !room.sounds && !shortRide.a.mPushFlg);
    shortRide.link.mProfName=7;
    for (int k=0;k<20;++k) shortRide.step(true);
    CHECK(shortRide.a.mMiniPushFlg && !shortRide.a.mPushFlg && !room.on);
    shortRide.link.mProfName=0xA8;
    shortRide.link.mEquipFlags=0;
    for (int k=0;k<20;++k) shortRide.step(true);
    CHECK(!room.on);
    shortRide.link.mEquipFlags=0x02000000;
    params.mFlags|=Act_c::FLAG_IS_TOGGLE;
    for (int k=0;k<40;++k) shortRide.step(true);
    for (int k=0;k<40;++k) shortRide.step(false);
    CHECK(room.on && room.reversals==1 && !room.clears);
    for (int k=0;k<40;++k) shortRide.step(true);
    CHECK(!room.on && room.reversals==2);
    Rig held(phase);
    held.step(true,true);
    held.step(false);
    CHECK(held.a.mPushTimer==1);
    held.step(false);
    CHECK(!held.a.mPushTimer);
    // A late rider starts at the very next switch read. Removal for
    // one half before the release delay expires cannot switch it off.
    Rig late(phase);
    for (int k=0;k<40;++k) {
        sample(k+phase);
        late.a._execute();
        CHECK(bool(late.a.mPushFlg)==(k>=6));
        rideCB(nullptr,&late.a,&late.link);
    }
    CHECK(receiver());
    late.i=40+phase;
    late.step(false);
    for (int k=0;k<3;++k) late.step(false);
    for (int k=0;k<20;++k) late.step(true);
    CHECK(receiver() && room.sets==1 && !room.clears && room.sounds==1);
    // A switch operated by another actor may move this plate without
    // authorizing a second save write. A zero aim request never fires.
    Rig external(phase);
    params.mFlags|=Act_c::FLAG_OBEY_SAVE|Act_c::FLAG_STAY_PRESSED;
    params.mTopLowerDelay=0;
    room.on=true;
    for (int k=0;k<40;++k) external.step(false);
    CHECK(external.a.mMode==2 && external.a.mTopAimHFrac==1 && !room.sets);
    room.on=false;
    for (int k=0;k<40;++k) external.step(false);
    CHECK(external.a.mMode==0 && !room.clears);
    Rig duplicate(phase);
    duplicate.step(true);
    owner=1;
    rideCB(nullptr,&duplicate.a,&duplicate.link);
    duplicate.step(false);
    CHECK(!duplicate.a.mPushTimer);
    Rig unsupported(phase);
    params.mVSpeedDecay=1.25f;
    for (int k=0;k<4;++k) {
        sample(k+phase);
        unsupported.a._execute();
    }
    CHECK(unsupported.top.moves==2 && std::isfinite(unsupported.a.mVSpeed));
}
void legacyTests(int n) {
    Rig r(0);
    daObjSwlight::Act_c lamp{};
    lamp.mode_active_moon_init();
    tag={};
    for (int k=0;k<n*4;++k) {
        sample(k,0,n);
        rideCB(nullptr,&r.a,&r.link);
        r.a._execute();
        lamp._execute();
        CHECK(lamp.mLightTimer==20-(k+1)/n);
        CHECK(r.top.moves==(k+1)/n);
        CHECK(bool(r.a.mPushFlg)==(k+1>=3*n));
    }
}
int main(int argc,char** argv) {
    if(argc>1) fault=argv[1];
    gate::profiles();
    for (int n:{1,2,4}) legacyTests(n);
    for (int phase:{0,1}) {
        lampTests(phase);
        heldChecks();
        environmentModes(phase);
        lightTests(phase);
        plateTests(phase);
    }
    std::puts("Hybrid environment: both phases passed");
}
