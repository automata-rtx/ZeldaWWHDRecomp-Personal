// SPDX-License-Identifier: MPL-2.0
// Link with runtime/src/t60/t60.cpp. No guest code or graphics device.
#include <cassert>
#include <cmath>
#include <cstdio>
#include "fork/hybrid_clock.h"
#include "t60/t60.h"
void log_msg(const char*, ...) {}
extern "C" unsigned wwhd_fork_hybrid();

float t60_camera_frame_take(int, float*);
int main() {
    using namespace fork::hybrid;
    assert(!active() && !requested());
    t60::set_n(4);
    for (unsigned id = 1; id <= 64; ++id) {
        wwhd_t60_hold30_request(id);
        wwhd_t60_hold30_request(id);
        assert(!wwhd_t60_held(id));
    }
    ++wwhd_t60_frame;
    for (unsigned id = 1; id <= 64; ++id) assert(wwhd_t60_held(id));
    wwhd_t60_hold30_request(42);
    ++wwhd_t60_frame;
    for (unsigned id = 1; id <= 64; ++id) assert(bool(wwhd_t60_held(id)) == (id == 42));
    t60::reset_pair();
    assert(!wwhd_t60_held(42));
    uint64_t frame = 0;
    t60::pass_begin(true, false, 0, 4, ++frame);
    for (int rate = 60; rate <= 240; ++rate) {
        request(true, rate);
        assert(latch() && active() && output() == rate);
        assert(t60::requested_n() == 4 && t60::selected_n() == 2 && t60::wants_fps() == 0);
        Clock clock;
        constexpr int64_t base = 1000000000LL;
        int64_t time = base;
        auto steps = t60::steps_run();
        int pictures = 0;
        for (int interval = 0; interval < 300; ++interval) {
            wwhd_t60_world60 = 1;
            for (int k = 0; k == 0 || k < window.count; ++k) {
                clock.finish(time);
                const int64_t due = clock.begin(time, rate, k, window);
                clock.started = due;
                time = due + 1000000;
                assert(window.count >= 2 && window.count <= 8);
                assert(window.fraction(k) > 0 && window.fraction(k) <= 1);
                assert(std::abs((due - base) - int64_t(pictures+1)*30*Clock::period / rate) <= 2);
                assert(std::abs((interval + double(window.fraction(k))) * rate - 30*(pictures+1)) < .0001);
                ++pictures;
                if (!k) continue;
                bool physical = k == window.middle;
                assert(t60::next_pass_step(true,true,k,window.count) == physical);
                assert(t60::next_pass_first(true,true,k,window.count) == physical);
                t60::pass_begin(true,true,k,window.count,frame);
                assert(t60::sub_step() == physical && step() == physical);
                assert(wwhd_fork_hybrid() == (physical ? 1u : 2u));
                assert(wwhd_t60_steps == 2);
                assert(t60::step_time() == frame + (k >= window.middle ? .5 : 0.));
            }
            assert(t60::next_pass_step_offset(true,false,0,window.count) == .5);
            t60::pass_begin(true,false,0,window.count,++frame);
            assert(step() && t60::tick30() && wwhd_t60_stepk == 2);
        }
        assert(t60::steps_run() - steps == 600);
        assert(pictures == 10*rate && !clock.rebases);
    }
    // FORK: manualCamera multiplies by dt once, even on repeated reads.
    float total = 0;
    wwhd_t60_world60 = 1;
    for (int slot = 1; slot < window.middle; ++slot)
        t60::pass_begin(true,true,slot,window.count,frame);
    for (int k=0; k<2; ++k) {
        inputTick.store(t60::steps_run() + 1);
        const auto key = sampleKey(frame);
        assert(key == sampleKey(frame + 1));
        if (k) {
            for (int slot=window.middle+1; slot<window.count; ++slot)
                t60::pass_begin(true,true,slot,window.count,frame);
            t60::pass_begin(true,false,0,window.count,++frame);
        } else t60::pass_begin(true,true,window.middle,window.count,frame);
        assert(t60::active() && step());
        wwhd_t60_dt = .5f;
        float pending = k ? -3.f : 8.f;
        float rate = t60_camera_frame_take(0, &pending);
        assert(pending == 0 && rate == t60_camera_frame_take(0, &pending));
        total += rate * wwhd_t60_dt;
    }
    assert(total == 5);
    wwhd_t60_dt = 1;
    // Title/menu fallback, then a live switch back to the exact previous choice.
    wwhd_t60_world60 = 0;
    for (int k = 1; k < 4; ++k) {
        t60::pass_begin(true,true,k,4,frame);
        assert(!step() && !t60::sub_step());
    }
    t60::pass_begin(true,false,0,4,++frame);
    assert(wwhd_t60_steps == 1 && step());
    disable();
    assert(active() && !requested() && latch() && !active());
    assert(t60::selected_n() == 4 && t60::wants_fps() == 120);
    // The last tick closes the previous pair, even when its draw starts
    // a different schedule. Then switch back during a real 4-step frame.
    t60::pass_begin(true,false,0,4,++frame);
    assert(!wwhd_fork_hybrid());
    wwhd_t60_world60 = 1;
    for (int k=1; k<4; ++k) t60::pass_begin(true,true,k,4,frame);
    request(true,120);
    assert(latch());
    t60::pass_begin(true,false,0,4,++frame);
    assert(wwhd_t60_steps==4 && !wwhd_fork_hybrid());
    wwhd_t60_world60 = 1;
    for (int k=1; k<4; ++k) t60::pass_begin(true,true,k,4,frame);
    disable();
    assert(latch());
    t60::pass_begin(true,false,0,4,++frame);
    assert(wwhd_t60_steps==2 && wwhd_fork_hybrid()==1);
    request(true,120);
    assert(latch());
    wwhd_t60_world60 = 1;
    t60::pass_begin(true,true,1,4,frame);
    assert(t60::active() && !step());
    t60::reset_pair();
    t60::pass_begin(true,false,0,4,++frame);
    assert(wwhd_t60_steps==1 && step() && wwhd_t60_first);
    Clock clock;
    auto due = clock.begin(1000000000LL,175,0,window);
    clock.started = due;
    clock.finish(due + 3*Clock::period);
    clock.begin(due + 3*Clock::period,175,0,window);
    assert(clock.rebases == 1 && window.count == 2 && window.middle == 1);
    puts("hybrid: 181 caps, per-pass input/step agreement, fallback, switch, stall OK");
}
