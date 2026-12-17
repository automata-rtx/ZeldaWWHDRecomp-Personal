// Offline sound dispatch test. The engine sink counts starts, without playback.
#include "runtime.h"
#include "fork/hybrid.h"
#include "t60/t60.h"
#include "t60/t60_audio.h"
#include <cassert>
#include <cstdlib>
#include <cstring>

void initScene();
void resetItem();
void scenePass(int sample, int crossing, float offset, bool withdraw, int expected);
void log_msg(const char*, ...) {}
uint64_t timebase::now() { return 0; }
namespace interp {
bool g_hold, g_logic_pass;
uint64_t g_logic_steps;
bool enabled() { return true; }
bool hold_pass() { return g_hold; }
uint64_t logic_steps() { return g_logic_steps; }
}
static bool g_in_execute;
static int wrappers, starts;
static bool collisionAllowed;
using u32 = uint32_t;
using f32 = float;
constexpr u32 ArmBgmSound = 0x806, zel_basic = 1;
constexpr float l_soundOne = 1, l_soundNegative = -1;
namespace gabi { u32 ea(u32 addr) { return addr; } }
u32 audioApi_hdArmBgmSe_0() { std::abort(); }
extern "C" void hook_0201EBA0(Cpu*);
u32 audioApi_JAIZelBasic_seStart_0(u32 self, u32 id, u32, u32, u32, u32, float, float, float, float) {
    Cpu c{};
    c.r[3] = self;
    c.r[4] = id;
    hook_0201EBA0(&c);
    return c.r[3];
}
#include "wrapper.inc"
extern "C" void f_025E1988_orig(Cpu* c) {
    if (c->r[3] == 0x826) ++wrappers;
    c->r[3] = mDoAud_seStartDefault(c->r[3]);
}
extern "C" void f_0201EBA0_orig(Cpu* c) {
    if (c->r[4] == 0x826) ++starts;
    c->r[3] = 42;
}
extern "C" void f_025E19CC_orig(Cpu* c) { c->r[3] = 42; }
extern "C" void f_025E1A04_orig(Cpu* c) { c->r[3] = 42; }
extern "C" void f_025E1A40_orig(Cpu* c) { c->r[3] = 42; }
extern "C" void f_025E1A7C_orig(Cpu* c) { c->r[3] = 42; }
extern "C" void f_025E1AA4_orig(Cpu* c) { c->r[3] = 42; }
#include "hooks.inc"
void mDoAud_seStart_id(u32 id) {
    assert(id == 0x826);
    Cpu c{};
    c.r[3] = id;
    hook_025E1988(&c);
}
static void probe(bool allowed) {
    for (auto hook : {hook_0201EBA0, hook_025E1988, hook_025E19CC, hook_025E1A04,
                      hook_025E1A40, hook_025E1A7C, hook_025E1AA4}) {
        Cpu c{};
        c.r[3] = c.r[4] = 0x835;
        hook(&c);
        assert(c.r[3] == (allowed ? 42u : 0u));
    }
}
void checkDrawAudio() { probe(!interp::g_hold); }
void checkCollisionAudio() { probe(collisionAllowed); }
static void pass(int slot, int count, bool physical) {
    interp::g_hold = slot != 0;
    if (!slot) ++interp::g_logic_steps;
    t60::pass_begin(true, interp::g_hold, slot, count, interp::g_logic_steps);
    collisionAllowed = physical;
    assert(t60::audio::ctl_runs(!slot) == !slot);
    // At N=1 the outer player hook owns interpolation scheduling.
    if (t60::active()) assert(t60::audio::player_runs() == !slot);
}
int main() {
    using namespace fork::hybrid;
    initScene();
    t60::set_n(2);
    pass(0, 4, true);
    for (int rate : {60, 120, 240}) {
        request(true, rate);
        latch();
        int count = rate / 30;
        for (int phase : {1, 2}) for (int test : {0, 1, 2}) {
            // Combined radius 2. Near miss, brief crossing, or cancellation
            // followed by a second crossing one interval later.
            resetItem();
            starts = wrappers = 0;
            int sample = 0;
            for (int interval = 0; interval < 2; ++interval) {
                wwhd_t60_world60 = 1;
                for (int k = 1; k <= count; ++k) {
                    bool physical = k == count / 2 || k == count;
                    pass(k % count, count, physical);
                    assert(step() == physical);
                    sample += physical;
                    bool retry = test == 2 && interval;
                    int expected = test != 0 && sample >= phase + (test == 2 ? 2 : 0);
                    scenePass(physical ? sample : 0, phase + (retry ? 2 : 0),
                              test ? 1.875f : 2.125f, test == 2 && !retry, expected);
                    assert(starts == expected && wrappers == expected);
                }
            }
        }
    }
    // Hybrid fallback has only a closing simulation step.
    resetItem();
    wwhd_t60_world60 = 0;
    for (int k = 1; k <= 4; ++k) {
        pass(k % 4, 4, k == 4);
        scenePass(0, 0, 0, false, 0);
    }
    // Legacy held draws keep the guard even on their converted steps.
    disable();
    latch();
    for (int n : {1, 2, 4}) {
        t60::set_n(n);
        wwhd_t60_world60 = 1;
        for (int k = 1; k <= 4; ++k) {
            pass(k % 4, 4, k == 4);
            scenePass(0, 0, 0, false, 0);
            g_in_execute = true;
            probe(k == 4 || t60::sub_step());
            g_in_execute = false;
            t60::audio::ui_step(true);
            probe(k == 4 || t60::sub_step());
            t60::audio::ui_step(false);
        }
    }
    std::puts("Hybrid collision and field pickup audio passed");
}
