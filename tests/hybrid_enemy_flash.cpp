// SPDX-License-Identifier: MPL-2.0
// Real guest layouts in a private blank page range. No game data or renderer.
#include <vector>
#include "hybrid_checks.h"
#include "fork/hybrid.h"
#include "f_pc/f_pc_t60_exec_proc.h"
#include "d/d_kankyo_6.h"
#include "d/t60conv.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

using d_kankyo_cpp::lighting6::EnvironmentColors;
extern "C" void ppc_trap(Cpu*, uint32_t) { std::abort(); }
constexpr u32 base = 0x20000000, env = base + 0x4000;
u32 wwhd_t60_exec_proc, wwhd_t60_exec_logic, wwhd_t60_exec_draw;
u32 wwhd_t60_tick30, wwhd_t60_first;
float wwhd_t60_dt = 0.5f;
namespace t60 {
bool sub_step() { return wwhd_t60_first != 0; }
}
namespace interp {
bool g_hold;
bool enabled() { return true; }
bool hold_pass() { return g_hold; }
uint64_t logic_steps() { return 0; }
}

extern "C" void f_025626A4_orig(Cpu*);
extern "C" void hook_025626A4(Cpu*);
// Route the ABI call to the production hook, with controlled environment colors.
static void setActorLight(u32 t, int type, cXyz* pos, dKy_tevstr_c* tev) {
    Cpu cpu{};
    cpu.r[3] = t;
    cpu.r[4] = type;
    cpu.r[5] = gabi::ea(pos);
    cpu.r[6] = gabi::ea(tev);
    hook_025626A4(&cpu);
}
#define dKy_getEnvlight() env
#define settingTevStruct setActorLight
#include "flash.inc"
#undef settingTevStruct
#undef dKy_getEnvlight

static int samples;
extern "C" void f_025626A4_orig(Cpu* cpu) {
    ++samples;
    copyTevWorkColors(cpu->r[3], cpu->r[6]);
    auto& tev = *gabi::at<dKy_tevstr_c>(cpu->r[6]);
    tev.mInitType = d_kankyo_cpp::lighting6::TevLightingSet;
    tev.mLightPosWorld.x = gabi::at<cXyz>(cpu->r[5])->x;
    tev.mFogColor.r = 16;
    tev.mFogEndZ = 6000;
}

static void pass(bool first, bool closing) {
    interp::tevstr_put_back();
    interp::g_hold = !closing;
    wwhd_t60_first = first;
    wwhd_t60_tick30 = closing;
}

static void pictures(fopAc_ac_c* actor, int cap, bool walking) {
    const int profile = actor->mProfName;
    const auto execute = profile == 0xBD ? bkLight : profile == 0xBC ? mo2Light :
                         profile == 0xD7 ? kiLight : ptLight;
    auto& tev = actor->tevStr;
    auto& work = *gabi::at<EnvironmentColors>(env);
    fork::hybrid::current = cap;
    samples = 0;
    int remainder = 0;
    tev.mColorC0.r = 240; // last room's bright light
    tev.mColorK0.b = 200;
    tev.mInitType = 124;
    int expectedRed = 240, expectedBlue = 200, expectedX = 0;
    tev.mLightPosWorld.x = 0;
    for (int frame = 0; frame < 6; ++frame) {
        fork::hybrid::Window w;
        w.plan(cap, remainder);
        const int red = walking ? 24 + 8 * frame : 24;
        work.mColorC0.r = red;
        work.mColorK0.b = red + 1;
        for (int slot = 1; slot <= w.count; ++slot) {
            const bool closing = slot == w.count;
            pass(slot == w.middle, closing);
            if (wwhd_t60_first || closing) {
                T60_EXEC_LOGIC(actor);
                actor->current.pos.x = walking ? 2 * frame + int(closing) : 0;
                execute(actor);
            }
            if (slot == w.middle) {
                expectedRed = red;
                expectedBlue = red + 1;
                expectedX = walking ? 2 * frame : 0;
            }
            T60_EXEC_DRAW(actor);
            hybridCheck("enemy-flash", samples == frame + (slot >= w.middle) && tev.mColorC0.r == expectedRed &&
                        tev.mColorK0.b == expectedBlue && tev.mLightPosWorld.x == expectedX,
                        "profile=%x cap=%d walk=%d frame=%d slot=%d red=%d expected=%d samples=%d",
                        profile, cap, walking, frame, slot, int(tev.mColorC0.r), expectedRed, samples);
        }
    }
}

static void controls(fopAc_ac_c* actor) {
    auto* other = gabi::at<fopAc_ac_c>(base + 0x1000);
    other->mProfName = 0xBD;
    auto& tev = actor->tevStr;
    for (int cap : {0, 120}) {
        fork::hybrid::current = cap;
        for (int profile : {0xBD, 0xBC, 0xD7, 0xF7, 0xBF, 0xA8}) {
            actor->mProfName = profile;
            pass(true, false);
            lightArrowFog(actor);
            {
                T60_EXEC_LOGIC(actor);
                bkLight(actor);
            }
            pass(false, true);
            const bool committed = cap && profile != 0xBF && profile != 0xA8;
            hybridCheck("enemy-flash-scope", tev.mFogColor.r == (committed ? 16 : 255) &&
                        tev.mFogEndZ == (committed ? 6000 : 2000), "profile=%x cap=%d", profile, cap);
        }
    }
    actor->mProfName = 0xBC;
    for (int mode = 0; mode < 3; ++mode) {
        pass(true, false);
        lightArrowFog(actor);
        {
            T60ExecProc scope(mode == 0 ? other : actor, mode != 1, mode != 0);
            bkLight(actor); // foreign TEV, draw only, or a draw nested in logic
            bkLight(actor);
        }
        pass(false, false);
        hybridCheck("enemy-flash-scope", tev.mFogColor.r == 255 && tev.mFogEndZ == 2000,
                    "draw rollback mode=%d", mode);
    }
}

int main() {
    if (!VirtualAlloc(ppc_ptr(base), 65536, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) return 2;
    auto* actor = gabi::at<fopAc_ac_c>(base);
    for (int profile : {0xBD, 0xBC, 0xD7, 0xF7}) {
        actor->mProfName = profile;
        for (int cap : {60, 90, 120, 144, 240})
            for (bool walking : {false, true}) pictures(actor, cap, walking);
    }
    controls(actor);
    VirtualFree(ppc_ptr(base), 0, MEM_RELEASE);
    return hybridResults();
}
