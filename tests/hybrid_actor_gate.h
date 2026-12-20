// Run the real per-process gate, including its real conversion table.
// The process list, pause flag and unrelated scene/camera services are synthetic.
#pragma once
float wwhd_t60_ran;
namespace gate {
namespace wind {
using lampRate::J3DFrameCtrl;
constexpr float materialZero=0;
void materialFrameUpdate(J3DFrameCtrl* ctrl) { ctrl->update(); }
namespace material_layout {
struct mDoExt_baseAnm { J3DFrameCtrl mFrameCtrl; u32 play(); };
}
struct dWindArrow_c {
    struct { material_layout::mDoExt_baseAnm mBtkAnm; } mModelInfo;
    u32 execute();
};
struct Power { float mPower; };
Power power;
Power* dKyw_get_wind_power() { return &power; }
#include "arrow.inc"
}
struct base_process_class {
    int mProfName;
    unsigned mBsPcId;
    daTagLight::Act_c* detector = nullptr;
    int mInitState = 2;
    bool paused = false;
    int calls = 0;
    float dt = 0;
    unsigned mParameters = 0;
    wind::dWindArrow_c* arrow = nullptr;
};
static int wwhd_fork_hlift_profile(){ return 0; }
static int fpcPause_IsEnable(base_process_class* p,int){ return p->paused; }
static int lockCalls;
static void wwhd_fork_lock_step(){ ++lockCalls; }
static bool t60_frame_work_proc(int id){ return id==7; }
static void wwhd_t60_input_after_scene(){}
static int wwhd_t60_pic_window(){return 0;}
static void wwhd_t60_pic_warn(int){CHECK(false);}
static void t60_pystat_line(unsigned){}
static void t60_cam_tick30_start(){}
static void t60_flatch_exec(int){}
static unsigned t60_frame_work_begin(){return 0;}
static void t60_frame_work_end(unsigned){}
static void t60_cull_exec(bool){}
static void wwhd_t60_fs_exec(unsigned,bool,bool){}
static unsigned dComIfGp_ea(){return 0;}
static void t60_pystat_link(){}
namespace t60py { static void note(unsigned){} }
namespace gabi {
using ::gabi::ea;
static unsigned player, sceneMode;
template<class T> T load(unsigned address){
    if (!player) return T(sceneMode);
    return T(address==0 ? player : address==player+4 ? 42 : 0xA8);
}
template<class T> T call(unsigned,base_process_class*){return 1;}
}
static int wwhd_t60_world60;
static unsigned shotKey, shotStamp;
static void wwhd_t60_latch_set(unsigned key,unsigned stamp) { shotKey=key; shotStamp=stamp; }
static int wwhd_t60_latch_pending(unsigned key,unsigned stamp) { return key==shotKey && stamp==shotStamp; }
static BOOL fpcBs_Execute(base_process_class* p) {
    ++p->calls;
    p->dt=t60::dt();
    if (p->arrow) return p->arrow->execute();
    return p->detector ? p->detector->_execute() : TRUE;
}
#define T60_EXEC_LOGIC(proc) ((void)0)
#define PLAY_OFF(field) 0
#include "executor.inc"
#undef PLAY_OFF
#undef T60_EXEC_LOGIC

static void dispatch(daTagLight::Act_c& d) {
    base_process_class p{d.mProfName,d.mBsPcId,&d};
    t60_set_dt(1);
    CHECK(fpcEx_Execute(&p) && p.calls==1 && p.dt==.5f && t60::dt()==1);
}
static void profiles() {
    base_process_class scene{7,12}, wind{0x13,13};
    for (int init : {1,2}) for (unsigned mode : {0u,1u,2u}) for (unsigned hybrid : {0u,1u}) {
        base_process_class paused{7,12};
        sample(0,hybrid);
        paused.paused=true;
        paused.mInitState=init;
        gabi::sceneMode=mode;
        wwhd_t60_world60=0;
        CHECK(!fpcEx_Execute(&paused) && !paused.calls);
        CHECK(wwhd_t60_world60==int(hybrid && init==2 && mode==1));
    }
    gabi::sceneMode=0;
    gabi::player=100;
    heldId=42;
    for (unsigned hybrid : {0u,1u}) {
        base_process_class camera{0x1DC,43}, link{0xA8,42}, hook{0xA9,44};
        sample(0,hybrid);
        CHECK(!fpcEx_Execute(&link) && !fpcEx_Execute(&hook));
        CHECK(bool(fpcEx_Execute(&camera))==bool(hybrid));
        sample(1,hybrid);
        CHECK(fpcEx_Execute(&camera) && camera.calls==int(1+hybrid) && camera.dt==(hybrid?.5f:1.f));
        CHECK(fpcEx_Execute(&link) && link.calls==1 && link.dt==1.f);
    }
    for (unsigned start : {0u,1u,2u,3u}) {
        base_process_class tip{0xA9,45};
        tip.mParameters=start;
        sample(0);
        CHECK(bool(fpcEx_Execute(&tip))==(start==1));
        tip.mParameters=start==1 ? 2 : 1;
        sample(1);
        CHECK(fpcEx_Execute(&tip) && tip.calls==(start==1?2:1) && tip.dt==(start==1?.5f:1.f));
    }
    heldId=gabi::player=0;
    // One simulated second of ordinary gameplay. Count the dispatches
    // separately from the consumer checks in the actor-specific fixtures.
    gabi::player=0x1000;
    constexpr int profiles60[] = {
        0xa8,0xa5,0xab,0x16,0x126, // Link, ship, sail grid, wind arrow, bomb
        0xbd,0xbc,0xcc,0xf2, // Bokoblin, Moblin, Mothula, dark energy
        0x6c,0x12a,0x41,0x78,0x44,0x16f // warp, cylinder, pot, lift, raft, Medli
    };
    for (int id : profiles60) {
        base_process_class p{id,id==0xa8 ? 42u : 123u};
        float elapsed=0;
        for(int i=0;i<60;++i){
            sample(i);
            t60_set_dt(1);
            CHECK(fpcEx_Execute(&p) && p.calls==i+1 && p.dt==.5f && t60::dt()==1);
            elapsed+=p.dt;
        }
        CHECK(elapsed==30);
        p.paused=true;
        sample(0);
        CHECK(!fpcEx_Execute(&p) && p.calls==60);
        p.paused=false;
        wwhd_t60_test_unconvert=id;
        for(int i=0;i<60;++i){
            sample(i);
            t60_set_dt(1);
            CHECK(bool(fpcEx_Execute(&p))==bool(i&1));
            CHECK(!(i&1) || p.dt==1.f);
        }
        CHECK(p.calls==90);
        wwhd_t60_test_unconvert=0;
    }
    printf("Hybrid dispatch passed for %zu profiles, 60 calls each and 30 in each negative control\n",
           sizeof(profiles60)/sizeof(profiles60[0]));
    // Follow the actual wind-arrow execute through its texture animation.
    // Exact binary rates cross the loop, stop and resume on either half.
    for (int phase : {0,1}) {
        base_process_class indicator{0x16,123};
        wind::dWindArrow_c arrow{};
        indicator.arrow=&arrow;
        float expected=0;
        for (int i=0; i<120; ++i) {
            sample(i+phase);
            float rate=i<37 ? 1.f : i<58 ? 0.f : .75f;
            wind::power.mPower=rate;
            CHECK(fpcEx_Execute(&indicator));
            expected=std::fmod(expected+rate*.5f,13.f);
            const auto& ctrl=arrow.mModelInfo.mBtkAnm.mFrameCtrl;
            CHECK(ctrl.mRate==rate && ctrl.mFrame==expected);
        }
    }
    // Bosses, separate parts, ground and player weapons. Test the actual
    // table and both dispatches. Actor fixtures separately have to prove
    // that execution reaches motion, registration and the receiving side.
    gabi::player=0x1000;
    for (int id : {0xea,0xdf,0xfa,0x64,0x1be,0xeb,0xec,0xed,0xf0,0x126,
                   0xee,0xef,0xd3,0xd4,0xd9,0xda,0xdb,0xa9,0xf1,0xf2,
                   0xf3,0xf4,0xf5,0x1c0,0xf6,0xd2,0xe1,0xe2,0xd0,0xcc,0xcd,0xcf,0x1d8,0x1b0}) {
        base_process_class part{id,123};
        part.mParameters=1;
        for (int i=0; i<2; ++i) {
            sample(i);
            t60_set_dt(1);
            CHECK(wwhd_t60_proc_converted(id));
            CHECK(fpcEx_Execute(&part) && part.calls==i+1 && part.dt==.5f && t60::dt()==1);
        }
        part.paused=true;
        sample(0);
        CHECK(!fpcEx_Execute(&part) && part.calls==2);
        part.paused=false;
        wwhd_t60_test_unconvert=id;
        CHECK(!wwhd_t60_proc_converted(id) && !fpcEx_Execute(&part));
        wwhd_t60_test_unconvert=0;
    }
    gabi::player=0;
    sample(0);
    CHECK(fpcEx_Execute(&scene) && scene.calls==1 && lockCalls==0);
    sample(1);
    CHECK(!fpcEx_Execute(&scene) && scene.calls==1 && lockCalls==1);
    sample(1,0);
    CHECK(!fpcEx_Execute(&scene) && lockCalls==1);
    sample(0,0);
    CHECK(!fpcEx_Execute(&wind));
    sample(1,0);
    CHECK(fpcEx_Execute(&wind) && wind.dt==1);
    base_process_class arrow{0x16,123};
    sample(0,0);
    CHECK(!wwhd_t60_proc_converted(0x16) && !fpcEx_Execute(&arrow));
    sample(1,0);
    CHECK(fpcEx_Execute(&arrow) && arrow.calls==1 && arrow.dt==1.f);
    for (int id : {0x13,0x16,0x26,0x27,0xa5,0xab,0x1dc,0xa8,0xbc,0xbd,0xbe,0xd7,0x16f,0x14e,0x5b,0x5c,0x5d,
                   0x10b,0x110,0x1b,0x1c,0x1d,0x1e,0x1d5,0x59,0x66,0x87,0xef,0x1ab}) {
        base_process_class p{id,123};
        for (int i=0; i<2; ++i) {
            sample(i);
            t60_set_dt(1);
            CHECK(wwhd_t60_proc_converted(id));
            CHECK(fpcEx_Execute(&p) && p.calls==i+1 && p.dt==.5f && t60::dt()==1);
        }
        sample(0);
        heldId=p.mBsPcId;
        CHECK(!fpcEx_Execute(&p));
        heldId=0;
        p.paused=true;
        CHECK(!fpcEx_Execute(&p));
        p.paused=false;
        wwhd_t60_test_unconvert=id;
        CHECK(!wwhd_t60_proc_converted(id) && !fpcEx_Execute(&p));
        wwhd_t60_test_unconvert=0;
        CHECK(p.calls==2);
    }
    base_process_class lamp{0x1d5,123};
    sample(0,0);
    CHECK(!wwhd_t60_proc_converted(0x1d5) && !fpcEx_Execute(&lamp));
    sample(1,0);
    CHECK(fpcEx_Execute(&lamp) && lamp.calls==1 && lamp.dt==1);
    // A lamp has the same profile as the detector. Its fade and animation
    // must not inherit the second detector update, even on a mode change.
    daTagLight::Act_c light{};
    Animation animation{};
    light.mProfName=0x1d5;
    light.mType=0;
    light.mParameters=(255<<16)|(255<<2);
    light.mpBtk=&animation;
    for (int i=0;i<6;i++) {
        sample(i);
        dispatch(light);
        CHECK(daTagLight::fades==(i+1)/2 && daTagLight::plays==(i+1)/2);
    }
}
}
