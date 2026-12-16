// Standalone checks for the decomp headers. No image, game assets or renderer.
// clang++ -std=c++20 -Idecomp/wwhd_src/include -Idecomp/tools/verify/include runtime/tools/fork/parity_test.cpp
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

// Only a controller word and an actor record are needed. Provide local storage
// instead of mapping a guest address space. The tests compare raw position bytes.
using u32 = uint32_t;
using u64 = uint64_t;
using BOOL = int;
constexpr BOOL FALSE = 0;
using s32 = int32_t;
using s16 = int16_t;
using f32 = float;
template<class T> using be = T;
struct cXyz { float x, y, z; };
struct J3DFrameCtrl { float mRate, mFrame; BOOL checkPass(float); };
namespace gabi {
alignas(16) unsigned char memory[2048];
template<class T> T* at(u32 addr) {
    assert(addr + sizeof(T) <= sizeof(memory));
    return reinterpret_cast<T*>(memory + addr);
}
u32 ea(const void* ptr) { return static_cast<const unsigned char*>(ptr) - memory; }
template<class T> struct Local { T* get(); T* operator->(); };
template<class T = void, class... Args> T call(u32, Args...);
template<class T> struct ptmf;
float fmuls_ppc(float, float);
}

#define GABI_GAME_BUILD 1
#define WWHD_FORK_INPUT_IMPL
#define WWHD_T60_FRAME_START_IMPL
#include "sead/InputState_t60.h"
#include "d/actor/d_a_player_t60.h"
#include "d/actor/d_a_player_heading_t60.h"
#include "d/actor/d_a_player_anm_t60.h"
#include "d/t60conv.h"

int wwhd_t60_scene_first = 1;
float wwhd_t60_dt;
u32 wwhd_t60_tick30, wwhd_t60_steps, wwhd_t60_first, wwhd_t60_stepk, wwhd_t60_step_counter;

static void step(u32 n, u32 k) {
    ++wwhd_t60_step_counter;
    wwhd_t60_steps = n;
    wwhd_t60_stepk = k;
    wwhd_t60_dt = 1.f / n;
    wwhd_t60_tick30 = k == n;
    wwhd_t60_first = k == 1;
}

static void test_latches() {
    wwhd_t60_step_counter = UINT32_MAX - 2;  // exercise unsigned wrap too
    for (u32 prev : {2, 3, 4}) for (u32 next : {1, 2, 3, 4}) {
        for (u32 k = 1; k <= prev; ++k) {
            step(prev, k);
            if (k == 1) {
                lkT60_counted(7, 0, 0);
                lkT60_headingNote(0, 200);
                lkT60_demoWalkNote(true, false);
            }
            assert(lkT60_countHeld(7, 0, 0) == (k > 1));
            assert(lkT60_headingWhole(100) == (k == prev ? 100 : 200));
            assert(lkT60_anmRemaining() == int(prev - k));
            assert(t60c::end() == (k == prev));
        }
        for (u32 k = 1; k <= next; ++k) {
            step(next, k);
            bool stop, release;
            assert(!lkT60_demoWalkHeld(&stop, &release));
            assert(!lkT60_countHeld(7, 0, 0));
            assert(lkT60_headingWhole(100) == 100);
            if (k > 1) assert(lkT60_anmRemaining() == -1); // no first play in this frame
        }
    }
    step(4, 4);
    wwhd_t60_dt = 1.f; // held Link gets only this execute
    assert(lkT60_countStep());
    assert(t60c::end());
}

static void test_input() {
    constexpr u32 pad = 16;
    auto& word = *gabi::at<u32>(pad);
    for (u32 prev : {1, 2, 3, 4}) for (u32 next : {1, 2, 3, 4}) {
        // Enumerate every held/released sequence for one button. First reads
        // precede pass_begin and see the previous rate. Late reads see the new rate.
        for (u32 pattern = 0; pattern < (1u << (prev + next)); ++pattern) {
            sead_t60::latePressReset(pad);
            u32 held = 0, pending = 0, sample = 0;
            for (u32 n : {prev, next, 1u}) {
                u32 presses = 0;
                for (u32 k = 1; k <= n; ++k) {
                    const u32 buttons = (pattern >> sample++) & 1;
                    const u32 press = buttons & ~held;
                    held = buttons;
                    presses |= press;
                    if (k == 1) {
                        ++wwhd_t60_step_counter;
                        word = press | sead_t60::latePressFirst(pad, press);
                        wwhd_t60_steps = n;
                        assert(word == (press | pending));
                        pending = 0;
                        wwhd_t60_input_after_scene();
                    } else {
                        step(n, k);
                        word = (word & ~sead_t60::latePressLater(pad, press)) | press;
                        pending |= press;
                    }
                    assert(word == presses);
                }
            }
        }
    }
    sead_t60::latePressLater(pad, 1);
    word = sead_t60::latePressFirst(pad, 0);
    assert(word == 1);
    // Preserve any other bits written while the scene handled the late press.
    word |= 4;
    wwhd_t60_input_after_scene();
    assert(word == 4);
    sead_t60::latePressLater(pad, 1);
    sead_t60::latePressReset(pad);
    assert(!sead_t60::latePressFirst(pad, 0));
    wwhd_t60_scene_first = 0;
    sead_t60::latePressLater(pad, 2);
    assert(!sead_t60::latePressFirst(pad, 0));
}

static void test_history() {
    constexpr u32 actor = 128;
    step(4, 1);
    *gabi::at<u32>(actor + 0x314) = 11;
    wwhd_t60_fs_exec(actor, true, true);
    for (u32 k = 2; k <= 4; ++k) step(4, k);
    step(1, 1);
    wwhd_t60_fs_exec(0, false, false); // executor's fallback notification
    wwhd_t60_fs_exec(0, false, false); // another actor must not advance it again
    step(4, 1);
    *gabi::at<u32>(actor + 0x300) = 22;
    *gabi::at<u32>(actor + 0x314) = 33;
    wwhd_t60_fs_exec(actor, true, true);
    for (u32 k = 2; k <= 4; ++k) step(4, k);
    u32 pos[3];
    assert(t60_fs_read(actor, 2, pos) && pos[0] == 22);
    wwhd_t60_fs_exec(actor, true, false);
    assert(t60_fs_read(actor, 3, pos) && pos[0] == 33);
    step(2, 1);
    *gabi::at<u32>(actor + 0x300) = 44;
    wwhd_t60_fs_exec(actor, true, true);
    step(2, 2);
    assert(t60_fs_read(actor, 2, pos) && pos[0] == 33); // adjacent high-rate frames
}

int main() {
    test_latches();
    test_input();
    test_history();
    puts("Frame latches, late button presses and position history passed.");
}
