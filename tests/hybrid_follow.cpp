// Run hybrid_follow.ps1. All addresses and services here are synthetic.
#include "d/d_camera_follow.h"
#include "d/d_camera_bg.h"
#include "d/d_camera_engine2.h"
#include "d/d_camera_lockon.h"
#include "d/d_camera_engine_t60.h"
#define WWHD_T60_CAM_WHOLE_IMPL
#include "d/d_camera_follow_whole_t60.h"
#include <algorithm>
#include <string_view>
#include <cstdio>

extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
void ppc_trap(Cpu*, u32) { std::abort(); }
void gmem_stack_fresh(u32 ea,u32 n,u32) { std::memset(PPC_MEM_BASE+ea,0,n); }
unsigned wwhd_t60_steps=2, wwhd_t60_step_counter=10, wwhd_t60_tick30, wwhd_t60_first;
T60Pad wwhd_t60_pad;
float wwhd_t60_dt;
static unsigned mode=1;
static unsigned observedKey, observedStamp;
extern "C" void wwhd_t60_latch_set(u32 key,u32 stamp){ observedKey=key; observedStamp=stamp; }
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" float wwhd_fork_camera_delta() { return mode==1 ? .5f : 0; }
static unsigned scopeBody;
extern "C" unsigned wwhd_fork_scope_live(u32 address) { return address == scopeBody; }
static std::string_view fault;
#define CHECK(test) do { if (!(test)) { std::printf("Failed %.*s line %d: %s\n",int(fault.size()),fault.data(),__LINE__,#test); std::exit(1); } } while (0)
struct View : dCamera_c {
    void follow(cXyz&, cXyz&);
    void ride(cXyz*,float,float);
    void recover(u32);
    void lift(cXyz*);
    bool hidden();
    s16 yaw(s16,float);
};
static int previews, rays;
static float wall;
u32 dCamera_c::Run() { ++previews; return 1; }
cXyz* dCamera_c::attentionPos(cXyz* p,fopAc_ac_c* actor) { p->copy(actor->current.pos); return p; }
static bool crosses(const cXyz* a,const cXyz* b) {
    ++rays;
    return std::min(float(a->x),float(b->x)) < wall && std::max(float(a->x),float(b->x)) >= wall;
}
bool dCamera_c::lineBGCheck(cXyz* a,cXyz* b,u8* line,u32 flags) {
    CHECK(flags==0x7F);
    if (!crosses(a,b)) return false;
    const float t=(wall-a->x)/(b->x-a->x);
    reinterpret_cast<dBgS_LinChk*>(line)->mLin.mEnd.set(wall,a->y+t*(b->y-a->y),a->z+t*(b->z-a->z));
    return true;
}
bool lockon_lineBGCheckBack(dCamera_c*,cXyz* a,cXyz* b,u32) { return crosses(a,b); }
bool lockon_lineBGCheck(dCamera_c*,cXyz* a,cXyz* b,u32) { return crosses(a,b); }
static void add(const cXyz* a,const cXyz* b,cXyz* out) { out->set(a->x+b->x,a->y+b->y,a->z+b->z); }
static void subtract(const cXyz* a,cXyz* out,const cXyz* b) { out->set(a->x-b->x,a->y-b->y,a->z-b->z); }
static void multiply(const cXyz* a,cXyz* out,const cXyz* b) { out->set(a->x*b->x,a->y*b->y,a->z*b->z); }
static void scale(const cXyz* a,cXyz* out,float k) { out->set(a->x*k,a->y*k,a->z*k); }
using CameraAngle=cSAngle_l;
constexpr u32 CheckWallUp=0x10;
static auto* cameraSetup(dCamera_c* v) { return reinterpret_cast<CameraBackgroundHD::Setup*>(v->mCamSetup); }
template<class T> T fieldRead(be<T>& v) { return v; }
#define cXyz_ml scale
static cM3dGPla* wallPlane() {
    auto* p=gabi::at<cM3dGPla>(0x22000);
    p->mNormal.set(1,0,0);
    return p;
}
#define dComIfG_Bgsp() nullptr
#define cameraFollowGetTriPla(bg,...) ((void)(bg),wallPlane())
#define dComIfGp_getPlayerStatus0(...) 0
#define camLinChk_ct_follow(...) ((void)0)
#define camLinChk_dt_follow(...) ((void)0)
#define eyePos(...) std::abort()
#define PSVECAdd add
#define cXyz_mi subtract
#define cameraFollowVectorMultiply multiply
#define cameraEngineVectorProduct multiply
#include "follow.inc"

namespace whole = camera_follow_whole_t60;
constexpr u32 body=0x11000, com=0x12800, cam=body-whole::kBodyOff;
static auto* c=gabi::at<View>(body);
static auto* link=gabi::at<fopAc_ac_c>(0x18000);
static auto* target=gabi::at<fopAc_ac_c>(0x19000);
static void reset(u32 alg) {
    camera_key_t60::release(body);
    camera_key_t60::enter(body);
    std::memset((void*)c,0,sizeof(*c));
    c->mCurModeTimer=c->mCurStyleTimer=20;
    c->mStyleSettle0=1;
    c->mCurStyle=alg;
    gabi::store<u32>(CAM_STYLES+alg*0x84+4,alg);
    link->mBsPcId=15;
    link->current.pos.set(100,15,0);
    target->mBsPcId=67;
    c->mpPlayerActor=link;
    if (alg==2) c->mpLockonTarget=target;
    wall=10000;
    rays=0;
}
static void step(bool end) {
    ++wwhd_t60_step_counter;
    wwhd_t60_tick30=end;
    wwhd_t60_first=!end;
    wwhd_t60_dt=.5f;
    if (!end) {
        camera_run_t60::noteFrameStart(c,com);
        whole::noteFrame(body,com,c->mCurStyle);
    } else {
        wwhd_t60_cam_tick30_start();
        CHECK(whole::wholeOnTick30(c,com));
        t60_set_dt(1);
    }
}
static void chase(u32 alg,float goal) {
    gabi::Local<cXyz> tgt,mul;
    tgt->set(goal,0,-goal);
    mul->set(.75f,.5f,.75f);
    if (alg==1) c->follow(*tgt,*mul);
    else {
        auto* work=reinterpret_cast<camera_engine2::RideWorkHD*>(c->mWork);
        work->mpShip=target;
        work->mCenterFollowRatio=1;
        c->ride(tgt.get(),.75f,.5f);
    }
}

// r=.75 gives a quarter of the error remaining at t=1. The particular
// solution for a target moving 12 units/frame is the target minus 4.
// All samples on this route (including the wall normal) are binary exact.
static void prime(u32 alg) {
    reset(alg);
    c->mViewCache.mCenter.set(-16,0,16);
    step(false); chase(alg,0);
    step(true); chase(alg,0);
    CHECK(c->mViewCache.mCenter.x==-4);
}
static void travel(u32 alg) {
    prime(alg);
    for (int i=1;i<=240;++i) {
        bool end=i%2==0;
        step(end);
        if (fault=="lag" && !end) s_followGoal().end.valid=false;
        chase(alg,6*i);
        CHECK(c->mViewCache.mCenter.x==6*i-4);
        CHECK(c->mViewCache.mCenter.z==4-6*i);
        CHECK(c->mViewCache.mCenter.y==0);
        CHECK(c->mCurModeTimer==20);
    }
    CHECK(rays==(alg==1 ? 242 : 0));
    step(false);
    // A new ship/player is not the old target continuing its velocity.
    if (alg==8) target->mBsPcId=89;
    else link->mBsPcId=89;
    chase(alg,1446);
    CHECK(c->mViewCache.mCenter.x==1441);
}
static void ship() {
    // Two cascaded .75 filters each trail the ship by four units.
    reset(8);
    auto* work=reinterpret_cast<camera_engine2::RideWorkHD*>(c->mWork);
    work->mpShip=target;
    work->mCenterFollowRatio=.75f;
    work->mCenterTarget.set(-16,0,0);
    c->mViewCache.mCenter.set(-20,0,0);
    gabi::Local<cXyz> r;
    step(false); step(true);
    r->set(0,0,0);
    c->ride(r,.75f,.75f);
    for (int i=1;i<=80;++i) {
        step(i%2==0);
        r->x=6*i;
        c->ride(r,.75f,.75f);
        CHECK(work->mCenterTarget.x==6*i-4);
        CHECK(c->mViewCache.mCenter.x==6*i-8);
    }
}
static void precision() {
    // Large coordinates: check the actual rounded full-step operation.
    // Splitting the .31 chase into two rounded adds loses progress here.
    reset(1);
    float x=319365;
    wall=400000;
    link->current.pos.x=x;
    c->mViewCache.mCenter.x=x;
    gabi::Local<cXyz> r,k;
    for (int i=0;i<96;++i) {
        const float goal=319365+(i+1)*.0625f;
        link->current.pos.x=goal;
        r->set(goal,0,0);
        for (bool end : {false,true}) {
            step(end);
            k->set(.31f,.31f,.31f);
            c->follow(*r,*k);
        }
        x+=(goal-x)*.31f;
        CHECK(c->mViewCache.mCenter.x==x);
    }
}
static void clips() {
    for (int first : {1,2}) {
        prime(1);
        for (int i=1;i<=6;++i) {
            step(i%2==0);
            // Plane slides through the segment for just one sample.
            wall=20+100*std::abs(i-first);
            chase(1,6*i);
            if (fault=="rewind" && i==1) s_followContact().hit.valid=false;
            double expected=6*i-4;
            if (i>=first) expected+=(21-(6*first-4))*std::exp2(first-i);
            CHECK(c->mViewCache.mCenter.x==expected);
        }
        CHECK(rays==8 && link->current.pos.x==100);
    }
    prime(1);
    step(false); wall=20; chase(1,6);
    step(true); wall=40; chase(1,12);
    CHECK(c->mViewCache.mCenter.x==41); // fresh clip replaces the old one
    step(false); wall=50; chase(1,18);
    step(true); wall=101; c->mCurStyle=3; chase(1,24);
    CHECK(c->mViewCache.mCenter.x==28.25f);
}
static void locks() {
    for (int first : {1,2}) {
        reset(2);
        c->mViewCache.mEye.x=80;
        c->mStickMainValueLast=1;
        auto* work=reinterpret_cast<LockonWork*>(c->mWork);
        for (int i=1;i<=122;++i) {
            step(i%2==0);
            // Centre 0, eye 80 and player 100. x=90 blocks just one ray.
            wall=i==first ? 60 : 90;
            if (fault=="lost" && i==2) s_lockonHidden().valid=false;
            bool hit=c->hidden();
            if (fault=="double" && i==2) work->m388-=1;
            CHECK(hit==(i>=first && i<=120));
            CHECK(work->m388==(i<first ? 0 : std::clamp(60-i/2,0,59)));
        }
        CHECK(rays==244);
    }
    reset(2); c->mViewCache.mEye.x=80;
    step(false); wall=40; CHECK(c->hidden());
    step(true); wall=101;
    if (fault!="stale") target->mBsPcId=71;
    CHECK(!c->hidden());
    step(false); wall=40; CHECK(c->hidden());
    step(true); CHECK(c->hidden());
    reset(2);
    step(false); step(true);
    c->mViewCache.mDirection.mU=32760;
    CHECK(c->yaw(32766,.75f)==6);
    step(false);
    CHECK(c->yaw(-32764,.75f)==14); // +6 across the seam, lead +2
    step(true); CHECK(c->yaw(-32758,.75f)==18);
    step(false); target->mBsPcId=93;
    CHECK(c->yaw(-32752,.75f)==24);
}
static void walls(u32 alg) {
    // A wall pulls the eye from 100 to 20 by .75 per frame. On a
    // half-frame contact, 60 remains, then the fresh clear ray recovers
    // halfway to the unblocked radius (80). The whole rerun alone gives 100.
    for (int phase : {1,2,3}) {
        reset(alg);
        cameraSetup(c)->mWallCushion=.75f;
        cameraSetup(c)->mWallBackCushion=.75f;
        c->mEye.z=100;
        c->mViewCache.mDirection.mRadius=100;
        c->mDirection.mRadius=100;
        gabi::Local<cXyz> w;
        w->set(0,0,20);
        step(false);
        if (phase&1) c->lift(w);
        c->mDirection.mRadius=c->mEye.z;
        s_wallStep().save(c,phase&1);
        CHECK(c->mEye.z==((phase&1) ? 60 : 100));
        step(true);
        if (fault=="wall") s_wallStep().sample.valid=false;
        if (phase&2) {
            c->lift(w);
            CHECK(c->mEye.z==(phase==3 ? 40 : 60));
        } else {
            c->recover(CheckWallUp);
            CHECK(c->mDirection.mRadius==80);
        }
    }
    reset(alg);
    step(false);
    auto& filter=s_wallStep();
    c->mDirection.mRadius=80;
    c->mDirection.mV=900;
    c->mEye.z=75;
    c->mEventFlags=0x4080;
    filter.save(c,true);
    step(true);
    CHECK(c->mDirection.mRadius==0);
    CHECK(filter.resume(c,false));
    CHECK(c->mDirection.mRadius==80 && c->mDirection.mV==900);
    CHECK(c->mEventFlags==0x4000);
    CHECK(!filter.resume(c,false));
    step(false); c->mEye.z=60;
    filter.save(c,false);
    step(true); CHECK(filter.resume(c,true));
    CHECK(c->mEye.z==60);
    step(false); filter.save(c,true);
    step(true); c->mCurType=5;
    CHECK(!filter.resume(c,true));
    reset(alg); step(false); s_wallStep().save(c,true);
    step(true);
    camera_key_t60::release(body);
    camera_key_t60::enter(body);
    CHECK(!s_wallStep().resume(c,true));
}
static void views() {
    for (u32 alg : {1u,2u,8u}) {
        reset(alg);
        for (int i=0;i<3;++i) {
            step(false);
            if (fault!="picture") whole::checkedView(c,alg);
            // A preview would call Run at dt=1, overwriting the free
            // sample. Picture extrapolation would replace the clipped eye.
            wwhd_t60_cam_follow_preview(cam);
            CHECK(!previews);
            CHECK(observedKey==(0xCA600000u ^ body) && observedStamp==t60_step_counter());
            gabi::store<float>(cam+0xDC,77);
            wwhd_t60_cam_follow_picture(cam);
            CHECK(gabi::load<float>(cam+0xDC)==77);
            step(true);
            gabi::store<float>(cam+0xDC,20+i);
            wwhd_t60_cam_follow_picture(cam);
        }
    }
    for (u32 alg : {4u,10u}) for (float stick : {0.f,.8f}) for (u32 owner : {0u,body,body+8}) {
        reset(alg);
        scopeBody=owner;
        wwhd_t60_pad.stick[2]=stick;
        step(false); whole::checkedView(c,alg);
        CHECK(observedStamp!=t60_step_counter());
        CHECK(!whole::g_followWhole().tracking);
        const bool restore = alg==4 && stick==0 && owner!=body;
        CHECK(whole::g_followWhole().follow==restore);
        scopeBody=0; // changing ownership must not alter the closing step
        wwhd_t60_pad.stick[2]=0;
        ++wwhd_t60_step_counter;
        wwhd_t60_tick30=1; wwhd_t60_first=0;
        CHECK(whole::wholeOnTick30(c,com)==restore);
    }
    for (unsigned m : {0u,2u}) {
        mode=m;
        reset(1); step(false); whole::checkedView(c,1);
        CHECK(!whole::g_followWhole().tracking && !hybridCamera::pair());
        c->mEye.z=72;
        s_wallStep().save(c,true);
        CHECK(!s_wallStep().sample.valid);
    }
    mode=1;
    reset(1); step(false);
    c->mCurStyleTimer=0;
    whole::checkedView(c,1);
    CHECK(!whole::g_followWhole().tracking);
    t60_set_dt(1); // preview recursion is never a real midpoint
    CHECK(!hybridCamera::pair());
    for (unsigned n : {1u,4u}) {
        wwhd_t60_steps=n;
        CHECK(!hybridCamera::pair());
    }
}

int main(int argc,char** argv) {
    if (argc>1) fault=argv[1];
    for (u32 a : {0x10000u,0x20000u,0x10040000u,0x101F0000u})
        CHECK(VirtualAlloc(PPC_MEM_BASE+a,65536,0x3000,4)==PPC_MEM_BASE+a);
    Cpu cpu{}; gabi::cpu=&cpu; cpu.r[1]=0x30000;
    travel(1); travel(8); ship(); precision(); clips(); locks();
    for (u32 alg : {1u,2u,8u}) walls(alg);
    views();
    std::puts("Hybrid follow passed. 560 linear samples, 96 large-coordinate frames, wall crossings, lock duration, recovery and view selection.");
}
