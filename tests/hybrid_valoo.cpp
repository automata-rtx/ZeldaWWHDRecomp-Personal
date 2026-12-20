// Offline Dragon Roost draw. Synthetic joints, real whole-frame guard and runtime history.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <mutex>
#include <unordered_map>
#include <vector>
#include "gabi.h"
using gabi::be;
#include "d/actor/d_a_dr_t60.h"
#include "d/actor/d_a_dr2_t60.h"
#include "d/actor/d_a_bb_t60.h"
#include "d/t60_npc.h"
#include "d/fork_hybrid.h"
#include "fork/hybrid.h"
#include "fork/hybrid_camera.h"
#include "interp_pacing.h"
#include "t60/t60_draw.h"
#include "hybrid_checks.h"
#include <windows.h>

constexpr u32 actor = 0x11000000, model = actor + 0x1000, joints = actor + 0x2000, matrices = actor + 0x3000;
constexpr int tongue = 0x20, n = tongue + 1;
static double stepTime, worldTime;
static unsigned passes, plays, calcs, lights, views, uploads;
static float drawn, uploaded, tailDrawn, drawnRoot;
static double maxError, maxTailError;

// Step driver and unrelated services referenced by t60_draw.cpp.
extern "C" {
void ppc_trap(Cpu*, u32) { std::abort(); }
float wwhd_t60_dt;
u32 wwhd_t60_tick30, wwhd_t60_steps = 2, wwhd_t60_first, wwhd_t60_step_counter, wwhd_t60_frame;
int wwhd_t60_test_convert, wwhd_t60_test_unconvert;
T60Pad wwhd_t60_pad;
int wwhd_fork_hlift_profile() { return 0; }
#include "converted.inc"
int wwhd_t60_test_converted(int) { return 0; }
int wwhd_t60_test_unconverted(int) { return 0; }
int t60_parse_convert_list(const char*, int*, int) { return 0; }
int wwhd_t60_held(u32) { return 0; }
void wwhd_t60_hold30_request(u32) { std::abort(); }
int wwhd_t60_latch_pending(u32, u32) { return 0; }
void wwhd_t60_latch_set(u32, u32) {}
void wwhd_t60py_swap_begin() {}
void wwhd_t60py_swap_end() {}
int wwhd_t60_pic_on() { return 0; }
void wwhd_t60_pic_record(u32, const void*, int, const float*, void (*)(u32,const void*,const float*,int),
                         void (*)(u32,const void*,float*)) { std::abort(); }
unsigned wwhd_fork_hybrid() {
    return !fork::hybrid::active() ? 0u : fork::hybrid::step() ? 1u : 2u;
}
}
namespace mods {
bool camera_turned_by_player() { return false; }
bool manual_camera_without_gesture() { return false; }
}
namespace fork::hybrid_camera {
std::optional<Sample> live(const Observation&) { return {}; }
}
namespace t60 {
bool active() { return true; }
u64 steps_run() { return wwhd_t60_step_counter; }
int selected_n() { return 2; }
double step_time() { return stepTime; }
bool sub_step() { return fork::hybrid::step() && !tick30(); }
namespace world { bool all_converted() { return false; } }
}

static float live() { return ldf32(matrices + 48 * tongue + 12); }
namespace passlog { void viewcalc(Cpu*) {} }
namespace interp {
using pacing::lerp_f;
std::mutex g_ubo_mu;
std::unordered_map<u32, u32> g_ubo_done;
double t60_world_time() { return worldTime; }
void f_027F55FC_orig(Cpu*) { ++views; drawn = live(); drawnRoot = ldf32(matrices + 12); }
void f_027F5018_orig(Cpu*) { ++uploads; uploaded = live(); }
void blend_world_matrix(const float*, const float*, float*, float);
#include "model.inc"
void blend_world_matrix(const float* a, const float* b, float* out, float t) { blend_mtx(a,b,out,t); }
}

// Only simulate the services around the actor functions. One animation frame
// translates a distal joint by 24 units. The root stays fixed.
struct cXyz { float x, y, z; };
struct Mtx34 {};
struct J3DModel { Mtx34* getAnmMtx(int) { return nullptr; } };
struct Morf {
    J3DModel body;
    bool tail = false;
    J3DModel* getModel() { return &body; }
    void play(void*, int, int) { ++plays; }
    void calc() { stf32(matrices + 48 * tongue + 12, 24.f * plays); }
    void entryDL() {
        if (tail) {
            u32 out[12];
            constexpr u32 block = actor + 0x5000;
            stf32(block + 12, stepTime == std::floor(stepTime) ? 0.f : 72.f);
            if (!t60::draw::model(model+512, joints+512, block, 1, worldTime, out)) std::abort();
            tailDrawn = gabi::f32_from_bits(__builtin_bswap32(out[3]));
            return;
        }
        Cpu cpu{};
        cpu.r[3] = model;
        if (!interp::t60_model(&cpu, model, joints, matrices, n)) std::abort();
    }
};
struct dr_class {
    u8 reserved[0x3d0];
    Morf* mpMorf;
    int mCountDownTimers[3], tevStr;
    cXyz eyePos, shape_angle, scale;
    struct { cXyz pos; } current;
};
struct {
    void settingTevStruct(int, cXyz*, int*) { ++lights; }
    void setLightTevColorType(J3DModel*, int*) {}
} g_env_light;
struct { float mScale = 1; } l_HIO;
enum { TEV_TYPE_ACTOR, DSNAP_TYPE_DR, DR1_JNT_J_DR_SITA2_e = tongue };
void dSnap_RegistFig(int, dr_class*, cXyz*, float, float, float, float) {}
void move(dr_class*) { ++plays; }
void daDr_setMtx(dr_class*) { stf32(matrices + 48 * tongue + 12, 24.f * ++calcs); }
Mtx34* calc_mtx() { return nullptr; }
void PSMTXCopy(Mtx34*, Mtx34*) {}
void MtxPosition(cXyz*, cXyz* eye) { eye->x = live(); }
#include "actor.inc"

namespace rope {
struct dr2_class {
    u8 reserved[0x3d0];
    Morf *mpMorf1, *mpMorf2;
    bool mShowDragon;
    int tevStr;
    struct { cXyz pos; } current;
};
namespace gabi {
using ::gabi::ea;
template<class T> struct Local {
    T value{};
    T* get() { return &value; }
    T* operator->() { return get(); }
};
}
namespace mDoMtx_stack_c {
void transS(float,float,float) {}
Mtx34* get() { return nullptr; }
}
float REG0_F(int) { return 0; }
void J3DModel_setBaseScale(J3DModel*, cXyz*) {}
void J3DModel_setBaseTRMtx(J3DModel*, Mtx34*) {}
int dKy_getEnvlight() { return 0; }
void settingTevStruct(int, int, cXyz*, int*) { ++lights; }
void setLightTevColorType(int, J3DModel*, int*) {}
void iwa_draw(dr2_class*) {}
void yuka_draw(dr2_class*) {}
#include "boss.inc"
}

static u32 id;
static void beginPass(int frame, bool close, bool mid) {
    fork::hybrid::gamePass = close || mid;
    wwhd_t60_tick30 = close;
    wwhd_t60_first = mid;
    t60::draw::pass_start(++passes);
    if (close || mid) {
        stepTime = frame + (mid ? .5 : 0.);
        ++wwhd_t60_step_counter;
        if (mid) ++wwhd_t60_frame;
        st32(0x101ff558, wwhd_t60_frame);
    }
}

static void run(int cap, bool boss, bool control = false) {
    auto* dr = gabi::at<dr_class>(actor);
    st32(actor + 4, ++id); // same actor and joint storage, fresh process
    st16(actor + 0xe, boss ? 0xdf : 0xde);
    Morf morf, tail;
    auto* dr2 = gabi::at<rope::dr2_class>(actor);
    if (boss) {
        tail.tail = true;
        dr2->mpMorf1 = &tail;
        dr2->mpMorf2 = &morf;
        dr2->mShowDragon = true;
    } else {
        dr->mpMorf = &morf;
        dr->mCountDownTimers[0] = 100;
    }
    plays = calcs = lights = 0;
    fork::hybrid::current = cap;
    int remainder = 0;
    for (int frame = 1; frame <= 10; ++frame) {
        auto& win = fork::hybrid::window;
        win.plan(cap, remainder);
        for (int slot = 0; slot < win.count; ++slot) {
            const bool close = slot == 0, mid = slot == win.middle;
            worldTime = frame - 1 + double(win.fraction(slot));
            beginPass(frame, close, mid);
            if (close || mid) {
                wwhd_t60_dt = .5f;
                // Negative control deliberately publishes the unchanged body as
                // a real midpoint before the actor can mark it as a picture.
                if (!boss && !(control && mid)) daDr_Execute(dr);
                wwhd_t60_dt = 1;
                t60::draw::note_execute(actor);
            }
            const auto previous = t60::draw::draw_begin(actor);
            if (control && mid) morf.entryDL();
            views = uploads = 0;
            tailDrawn = NAN;
            if (boss) rope::daDr2_Draw(dr2);
            else daDr_Draw(dr);
            t60::draw::draw_end(previous);
            hybridCheck("valoo-logic", plays == unsigned(frame) && lights == unsigned(frame*(1+boss)) && live() == frame*24 &&
                        (boss || (calcs == unsigned(frame) && dr->mCountDownTimers[0] == 100-frame && dr->eyePos.x == live())),
                        "boss %d cap %d frame %d slot %d", boss,cap,frame,slot);
            if (control) {
                if (frame == 2 && slot == 1)
                    hybridCheck("valoo-control", drawn == 24.f, "false midpoint drew %g", drawn);
                continue;
            }
            // Independent uniform display grid. Only the newest pose exists at creation.
            const double time = ((frame-1)*cap/30 + slot+1) * 30. / cap;
            const double expected = frame == 1 ? 24 : 24. * time;
            const bool blended = expected != 24*frame;
            const double error = std::abs(drawn-expected);
            maxError = std::max(maxError,error);
            hybridCheck(boss ? "valoo-rope" : "valoo-joints", views == 1 && error <= 2*std::ldexp(1.,-16) &&
                        uploads == unsigned(blended) && (!blended || uploaded == drawn),
                        "cap %d frame %d slot %d got %.9g expected %.9g uploads %u", cap,frame,slot,drawn,expected,uploads);
            if (boss) {
                const double expectedTail = frame == 1 ? 0 : 144 * std::min(frame-time, time-frame+1);
                const double tailError = std::abs(tailDrawn-expectedTail);
                maxTailError = std::max(maxTailError,tailError);
                hybridCheck("valoo-tail", tailError <= 2*std::ldexp(1.,-17),
                            "cap %d frame %d slot %d got %g expected %g", cap,frame,slot,tailDrawn,expectedTail);
            }
        }
    }
    // Extra draws outside paired Hybrid must not set a new picture marker.
    fork::hybrid::gamePass = false;
    wwhd_t60_tick30 = 0;
    for (int rate : {0,cap}) {
        fork::hybrid::current = rate;
        wwhd_t60_steps = rate ? 1 : 2;
        t60::draw::pass_start(++passes);
        const auto previous = t60::draw::draw_begin(actor);
        if (boss) rope::daDr2_Draw(dr2);
        else daDr_Draw(dr);
        t60::draw::draw_end(previous);
        hybridCheck("valoo-mode", !t60::draw::picture_step(actor), "boss %d rate %d",boss,rate);
    }
    wwhd_t60_steps = 2;
}

// No draw-side renewal. Use the guard operations of Kamome, WBird and
// Kargaroc. Model the Hyoi gull switching to per-step flight and back.
struct kamome_class;
struct daWbird_c;
constexpr u32 word = actor + 0x6000;
constexpr u32 wing = matrices + 48 * tongue + 12;
static double maxRootError, maxWingError, maxWordError;

template<class A>
static void flight(int cap, int profile, const t60w::Ops<A>& ops) {
    st32(actor + 4, ++id);
    st16(actor + 0xe, profile);
    fork::hybrid::current = cap;
    int remainder = 0, sample = 0, updates = 0;
    Morf bird;
    for (int frame = 1; frame <= 6; ++frame) {
        auto& win = fork::hybrid::window;
        win.plan(cap, remainder);
        for (int slot = 0; slot < win.count; ++slot) {
            const bool close = slot == 0, mid = slot == win.middle;
            const bool player = profile == 0xc3 && (frame + mid == 3 || frame + mid == 4);
            worldTime = frame - 1 + double(win.fraction(slot));
            beginPass(frame, close, mid);
            if (close || mid) {
                wwhd_t60_dt = .5f;
                auto update = [&] {
                    ++updates;
                    // A real turn at 2.5, then a genuine stationary sample at 3.5.
                    const float t = mid ? (frame == 2 ? 1.f : 3.f) : float(frame);
                    stf32(matrices + 12, 16*t + (frame >= 5 ? 512 : 0));
                    stf32(wing, 32*t);
                    stf32(word, -16*t);
                };
                if (player) update();
                else {
                    t60w::Guard<A> guard(gabi::at<A>(actor), ops);
                    if (!guard.skip) {
                        update();
                        guard.model = true;
                    }
                }
                wwhd_t60_dt = 1;
                t60::draw::note_execute(actor);
            }
            hybridCheck("flight-guard", t60::draw::picture_step(actor) == (mid && !player) &&
                        t60::draw::stepped_this_pass(actor) == (mid && player),
                        "%x cap %d frame %d slot %d", profile,cap,frame,slot);
            const auto previous = t60::draw::draw_begin(actor);
            const float root = ldf32(matrices + 12), joint = live(), original = ldf32(word);
            bird.entryDL();
            t60::draw::draw_end(previous);
            t60::draw::words_begin(actor, word, 1, 1);
            const float packet = ldf32(word);
            t60::draw::words_end(word);
            hybridCheck("flight-restore", root == ldf32(matrices + 12) && live() == joint && ldf32(word) == original,
                        "%x cap %d frame %d slot %d", profile,cap,frame,slot);

            // Uniform output deadlines independent of the scheduler's rounded fractions.
            const double time = ++sample * 30. / cap;
            double t = std::max(1., time);
            if (profile == 0xc3 && frame == 3) t = time <= 2.5 ? 2 - 2*(time-2) : 1 + 4*(time-2.5);
            if (profile == 0xc3 && frame == 4) t = 3 + 2*std::max(0., time-3.5);
            // The >400 root jump cuts the whole model, including the continuous wing.
            const double pose = frame == 5 ? 5 : t;
            const double x = 16*pose + (frame >= 5 ? 512 : 0);
            const double rootError = std::abs(drawnRoot-x), wingError = std::abs(drawn-32*pose);
            const double wordError = std::abs(packet+16*t);
            maxRootError = std::max(maxRootError, rootError);
            maxWingError = std::max(maxWingError, wingError);
            maxWordError = std::max(maxWordError, wordError);
            // Two float spacings at the maximum root (608), wing (192) and word (96).
            hybridCheck(frame == 5 ? "flight-cut" : profile == 0xc3 ? "flight-switch" : "flight-whole",
                        rootError <= 2*std::ldexp(1.,-14) && wingError <= 2*std::ldexp(1.,-16),
                        "%x cap %d sample %d root %g/%g wing %g/%g", profile,cap,sample,drawnRoot,x,drawn,32*pose);
            hybridCheck("flight-words", wordError <= 2*std::ldexp(1.,-17),
                        "%x cap %d sample %d got %g expected %g", profile,cap,sample,packet,-16*t);
        }
    }
    hybridCheck("flight-count", sample == cap/5 && updates == (profile == 0xc3 ? 8 : 6),
                "%x cap %d samples %d updates %d", profile,cap,sample,updates);
}

#include "hybrid_wind_arrow.h"

extern "C" void wwhd_t60_draw_heldrigid(u32 actor);

static void placement() {
    // Companion placement and skeleton run on different clocks. Release
    // before the last few draws of the first move, then reattach and cut.
    fork::hybrid::current = 240;
    st32(actor + 4, ++id);
    st16(actor + 0xe, 0x16f);
    constexpr u32 base = model + 0xc8;
    for (int axis : {0,5,10}) stf32(base + 4*axis, 1);
    Morf body;
    for (int frame = 1; frame <= 4; ++frame) {
        for (int slot = 0; slot < 8; ++slot) {
            const bool mid = slot == 4;
            beginPass(frame, slot == 0, mid);
            const float f = (slot+1)/8.f;
            worldTime = frame-1 + f;
            if (slot == 0 || mid) {
                const bool held = mid && frame != 2;
                const float x = (held ? 64 : 0) + (frame == 4 ? 512 : 0);
                stf32(base + 12, x);
                stf32(matrices + 12, x);
                stf32(wing, x + 32*frame);
                if (mid) {
                    t60w_picture_step(actor);
                    if (held) wwhd_t60_draw_heldrigid(actor);
                }
                t60::draw::note_execute(actor);
            }
            const auto previous = t60::draw::draw_begin(actor);
            body.entryDL();
            t60::draw::draw_end(previous);
            const float x = frame == 4 ? 512 : frame == 2 ? 128*std::min(f,1-f) : 0;
            const float joint = x + 32*(frame == 4 ? 4 : std::max(1.,worldTime));
            hybridCheck("flight-placement", drawnRoot == x && drawn == joint,
                        "frame %d slot %d root %g/%g joint %g/%g", frame,slot,drawnRoot,x,drawn,joint);
        }
    }
}

static void lateDraw() {
    // No submission until a display pass. A draw-only body marker after
    // note_execute must leave another model's first real sample available.
    st16(actor + 0xe, 0xc2);
    enum Case { guarded, legacy, drawOnly, single, replaced, disabled };
    for (Case mode : {guarded, legacy, drawOnly, single, replaced, disabled}) {
        st32(actor + 4, ++id);
        fork::hybrid::current = mode == legacy ? 0 : 120;
        beginPass(1, false, true);
        if (mode != drawOnly) t60w_picture_step(actor);
        t60::draw::note_execute(actor);
        if (mode == drawOnly) t60w_picture_step(actor);
        if (mode == single) wwhd_t60_steps = 1;
        if (mode == replaced) st32(actor + 4, ++id);
        if (mode == disabled) fork::hybrid::current = 0;
        beginPass(1, false, false);
        u32 out[12];
        const auto previous = t60::draw::draw_begin(actor);
        const bool kept = t60::draw::model(model, joints, matrices, 1, 1., out);
        t60::draw::draw_end(previous);
        hybridCheck("flight-late", kept == (mode != guarded && mode != replaced) && !t60::draw::picture_step(actor),
                    "mode %d kept %d", mode,kept);
        wwhd_t60_steps = 2;
    }
}

int main() {
    // Blank pages for the frame counter, empty player slot and the synthetic actor.
    for (u32 page : {0x101f0000u, 0x10470000u, actor})
        if (!VirtualAlloc(ppc_ptr(page), 65536, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) return 2;
    for (int j = 0; j < n; ++j)
        for (int axis : {0,5,10}) stf32(matrices + 48*j + 4*axis,1);
    for (int axis : {0,5,10}) stf32(actor + 0x5000 + 4*axis,1);
    for (bool boss : {false,true}) {
        run(120, boss, true);
        for (int cap : {60,90,120,144,175,240}) run(cap, boss);
    }
    std::printf("Valoo max translation error body %.9g tail %.9g\n", maxError, maxTailError);
    for (int cap : {60,90,120,144,175,240}) {
        flight(cap, 0xc2, t60npc::Logic<kamome_class>::kOps);
        flight(cap, 0xc3, t60npc::Logic<kamome_class>::kOps);
        flight(cap, 0xc4, t60objw::Logic<daWbird_c>::kOps);
        flight(cap, 0xb5, bb_t60::ops());
    }
    std::printf("Flight max error root %.9g wing %.9g word %.9g\n", maxRootError, maxWingError, maxWordError);
    placement();
    lateDraw();
    for (int cap : {60,90,120,144,175,240}) wind_test::run(cap);
    return hybridResults();
}
