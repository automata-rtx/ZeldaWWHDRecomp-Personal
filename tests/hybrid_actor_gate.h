// Run the real per-process gate, including its real conversion table.
// The process list, pause flag and unrelated scene/camera services are synthetic.
#pragma once
float wwhd_t60_ran;
namespace gate {
struct base_process_class {
    int mProfName;
    unsigned mBsPcId;
    daTagLight::Act_c* detector = nullptr;
    int mInitState = 2;
    bool paused = false;
    int calls = 0;
    float dt = 0;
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
template<class T> T load(unsigned){return 0;}
template<class T> T call(unsigned,base_process_class*){return 1;}
}
static BOOL fpcBs_Execute(base_process_class* p) {
    ++p->calls;
    p->dt=t60::dt();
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
    for (int id : {0x13,0x26,0x27,0xa5,0x1dc,0xa8,0xbc,0xbd,0xbe,0xd7,0x16f,0x14e,0x5b,0x5c,0x5d,
                   0x10b,0x110,0x1b,0x1c,0x1d,0x1e,0x1d5}) {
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
