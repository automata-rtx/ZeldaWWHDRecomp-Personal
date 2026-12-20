// Run with tests/fork_jump_merge.ps1 -NegativeControls. The script inserts
// the player code at jump.inc. No archive, live input or game process.
#define GABI_GAME_BUILD 1
#include "d/actor/d_a_player_main_02.h"
#include "d/actor/d_a_player_main_03.h"
#include "d/actor/d_a_player_main_04.h"
#include "d/actor/d_a_player_main_04_collision.h"
#include "d/actor/d_a_player_t60.h"
#include "d/actor/d_a_player_bghit_t60.h"
#include "d/actor/d_a_player_landline_t60.h"
#include "d/actor/d_a_player_landhist_t60.h"
#include "d/actor/d_a_player_stepdown_t60.h"
#include "hybrid_reference.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string_view>
#include <unordered_map>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

float wwhd_t60_dt;
u32 wwhd_t60_steps, wwhd_t60_first, wwhd_t60_tick30, wwhd_t60_stepk, wwhd_t60_step_counter;
u32 wwhd_fork_hit_stop_steps;
static unsigned mode;
static std::unordered_map<u32,u32> latches;
extern "C" unsigned wwhd_fork_hybrid() { return mode; }
extern "C" void ppc_trap(Cpu*, u32) { std::abort(); }
extern "C" void wwhd_t60_latch_set(u32 key, u32 stamp) { latches[key] = stamp; }
extern "C" int wwhd_t60_latch_pending(u32 key, u32 stamp) {
    return latches.contains(key) && latches.at(key) == stamp;
}
BOOL LinkPoseApi::checkHeavyStateOn(daPy_lk_c*) { return false; }
BOOL daPy_lk_c::checkHeavyStateOn() { return false; }
BOOL daPy_lk_c::setSingleMoveAnime(int,float,float,int,float) { return true; }
void daPy_lk_c::setWaterY() {}
void daPy_lk_c::autoGroundHit() {}
static void checkFloor(daPy_lk_c* p) {
    if (p->current.pos.y <= 0 && p->speed.y <= 0) {
        p->current.pos.y = p->speed.y = 0;
        p->mAcch.m_flags = p->mAcch.m_flags | dBgS_Acch::GROUND_HIT;
    }
}
constexpr double unit = 6.283185307179586 / 65536;
#define cM_scos(a) float(std::cos((a)*unit))
#define cM_ssin(a) float(std::sin((a)*unit))
#define LinkActionVoiceStart(...) ((void)0)
#define PORT_LINK_MOVE(p) (p)
#include "jump.inc"

struct Launch {
    const char* name;
    int proc, arg;
    double vx, vy, vz, gravity;
};
static const Launch launches[] = {
    {"left", 10, 2, 30*std::cos(0x1838*unit), 30*std::sin(0x1838*unit), 0, -2.4f},
    {"right", 10, 3, -30*std::cos(0x1838*unit), 30*std::sin(0x1838*unit), 0, -2.4f},
    {"flip", 0x22, 0, 0, 19, -22.5, -3},
    {"jump-cut", 0x5b, 0, 0, 27, 18, -3},
    {"short-cut", 0x5b, 1, 0, 18, 9, -3},
};
static std::string_view fault;

static void run(const Launch& a, bool hybrid, unsigned n, unsigned phase, bool walking) {
    auto* p = gabi::at<daPy_lk_c>(0x10000000);
    std::memset(static_cast<void*>(p), 0, sizeof(*p));
    p->mCurProc = walking ? 9 : 0x23; // landing bypasses forkDodgeRemainder
    p->gravity = -2.5f;
    p->maxFallSpeed = -175;
    p->mNormalSpeed = 12;
    p->mAcch.m_flags = dBgS_Acch::GROUND_HIT;
    mode = hybrid;
    wwhd_t60_steps = n;
    wwhd_t60_dt = 1.f/n;
    for (unsigned i = 0; i < 2*n; ++i) {
        wwhd_t60_stepk = i%n + 1;
        wwhd_t60_first = i%n == 0;
        wwhd_t60_tick30 = i%n == n-1;
        ++wwhd_t60_step_counter;
        if (wwhd_t60_first) *gabi::at<be<u32>>(0x101ff558) = wwhd_t60_step_counter;
        p->old.pos.copy(p->current.pos);
        if (i == phase + (fault == "delayed")) {
            if (a.proc == 10) p->procSideStep_init(a.arg);
            else if (a.proc == 0x22) p->procBackJump_init();
            else p->procJumpCut_init(a.arg);
        }
        // Supply cardinal horizontal movement from the actual initializer.
        const s16 yaw = p->current.angle.y;
        p->speed.x = yaw == 0x4000 ? float(p->mNormalSpeed) : yaw == -0x4000 ? -p->mNormalSpeed : 0.f;
        p->speed.z = yaw == 0 ? float(p->mNormalSpeed) : yaw == -0x8000 ? -p->mNormalSpeed : 0.f;
        // Faults affect the supplied clock or entry stamp, never the reference.
        if (i == phase && fault == "whole") mode = 0;
        if (i == phase && fault == "half") mode = 1;
        if (i == phase && fault == "stale")
            wwhd_t60_latch_set(lkT60Bg::entryStepKey(gabi::ea(&p->mCurProc)), t60_step_counter()-1);
        p->execute();
        mode = hybrid;

        const bool launched = i >= phase;
        // Legacy #1072 closes on the full stock move even after late input.
        // Hybrid measures from the actual edge and retains the approach.
        const bool whole = !hybrid && i+1 >= n;
        const double t = !launched ? 0 : (i+1 - (whole ? 0 : phase))/double(n);
        const double approach = whole ? 0 : 12.0*(launched ? phase : i+1)/n;
        const auto arc = hybridReference::semiImplicitArc(0, a.vy, a.gravity, -175, t);
        auto check = [&](const char* field, double got, double expected, double tolerance = 0) {
            if (std::abs(got-expected) <= tolerance) return;
            // Only the intended launch-height error counts as a detected fault.
            const bool caught = !fault.empty() && i == phase && std::string_view(field) == "y" &&
                                std::isfinite(got) && (fault == "whole" ? got > expected : got < expected);
            std::fprintf(caught ? stdout : stderr,
                         "%s %s %s %s N%u phase=%u step=%u %s %.10g expected %.10g\n",
                         caught ? "Rejected" : "Failure", fault.empty() ? "baseline" : fault.data(),
                         hybrid ? "Hybrid" : "True", a.name, n, phase, i, field, got, expected);
            std::exit(caught ? 3 : 1);
        };
        // Only the hop is non-dyadic. Trig rounds below 1, launch and
        // gravity adds below 32. Each move and position rounds below 64.
        const double launchError = 30*0x1p-25 + 0x1p-20;
        const double speedError = a.proc == 10 ? launchError + (i+1)*0x1p-20 : 0;
        const double posError = a.proc == 10 ? t*speedError + (i+1)*2*0x1p-19 : 0;
        check("y", p->current.pos.y, arc.position, posError);
        check("vy", p->speed.y, launched ? arc.velocity : 0, speedError);
        check("x", p->current.pos.x, a.vx*t, posError);
        check("z", p->current.pos.z, approach + a.vz*t);
        check("ground", p->mAcch.ChkGroundHit(), !launched);
        if (launched) check("procedure", p->mCurProc, a.proc);
    }
}

int main(int argc, char** argv) {
    for (u32 ea : {0x10000000u, 0x101f0000u})
        assert(VirtualAlloc(ppc_ptr(ea), 65536, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE) == ppc_ptr(ea));
    if (argc > 1) {
        fault = argv[1];
        if (fault == "whole") run(launches[0], true, 2, 1, false);
        if (fault == "half") run(launches[3], false, 2, 1, false);
        if (fault == "delayed") run(launches[3], true, 2, 0, false);
        if (fault == "stale") run(launches[2], false, 2, 1, false);
        return 2; // fault escaped detection
    }
    for (const auto& a : launches) {
        for (unsigned phase : {0u,1u}) {
            run(a, true, 2, phase, false);
            run(a, true, 2, phase, true);
            run(a, false, 2, phase, false);
        }
        for (unsigned phase = 0; phase < 4; ++phase) run(a, false, 4, phase, false);
    }
    std::puts("Jump merge passed 50 launch cases");
}
