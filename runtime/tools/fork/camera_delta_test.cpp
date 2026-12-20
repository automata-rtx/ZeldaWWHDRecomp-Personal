// SPDX-License-Identifier: MPL-2.0
// Standalone. Use the same include paths as parity_test.cpp.
#define GABI_GAME_BUILD 1
#include <cassert>
#include <cmath>
#include <cstdio>
#include "fork/camera_delta.h"
#include "fork/cam_release.h"
#include "fork/gyro_aim.h"
#include "d/d_camera_delta_t60.h"

using namespace camera_delta_t60;
using namespace fork::camera_delta;
static unsigned hybridMode;
extern "C" {
unsigned wwhd_fork_hybrid() { return hybridMode; }
float wwhd_t60_dt = 1;
uint32_t wwhd_t60_steps = 1;
T60Pad wwhd_t60_pad{};
float wwhd_fork_camera_delta() { return synthetic ? 0 : timebase.elapsed; }
}

static void stepAt(double seconds, int n, bool enabled = true) {
    wwhd_t60_steps = n;
    wwhd_t60_dt = 1.0f / n;
    timebase.sample(Clock::time_point(std::chrono::duration_cast<Clock::duration>(
                        std::chrono::duration<double>(seconds))), n, enabled);
}

static void near(double a, double b, double tolerance = 1e-5) {
    assert(std::abs(a - b) < tolerance);
}

// Two seconds. Change the number of steps AND the duration of individual
// steps. Compare to elapsed wall time independently of the nominal rate.
static void turn(int hz, float direction) {
    timebase = {};
    stepAt(0, 4);
    Remainder carry;
    int16_t facing = 0;
    double time = 0, orbitDegrees = 0, pitch = 0, remaining = 1;
    int samples = 0;
    for (int frame = 0; frame < 60; ++frame) {
        const int fps = hz ? hz : frame < 30 ? 120 : 100;
        const int n = fps == 100 ? (frame % 3 == 0 ? 4 : 3) : fps / 30;
        for (int i = 0; i < n; ++i) {
            ++samples;
            time += (hz == 0 && fps == 100 ? (samples % 2 ? 0.75 : 1.25) : 1.0) / fps;
            stepAt(time, n);
            const float dt = rateStep(true);
            orbitDegrees += direction * 6 * dt;
            pitch += direction * .01 * dt;
            remaining *= 1 - t60_ratio(.05f, dt);
            float deg = yawShare(direction * .537f, dt, false);
            if (n > 1) deg += carry.take(samples, facing);
            const int16_t delta = int16_t(deg * 182.04445f);
            facing = int16_t(facing + delta);
            if (n > 1) carry.save(samples, deg, delta, facing);
            near(yawShare(.7f, dt, true), .7);
            for (bool view : {false, true}) {
                float x = .23f, y = -.32f;
                motion::gyro_step_input(x, y, t60::dt(), view);
                near(yawShare(x, rateStep(false), view), .23);
                near(y * rateStep(false), -.32);
            }
        }
    }
    near(time, 2);
    near(orbitDegrees, 360 * direction, .0001);
    near(pitch, .6 * direction);
    near(remaining, std::pow(.95, 60));
    if (hz != 30) near(facing, direction * .537 * 60 * 65536 / 360, 1.01);
    assert(samples == (hz ? hz * 2 : 220));
}

int main() {
    hybridMode = 1;
    fork::camera_delta::begin(2, true);
    near(timebase.elapsed, .5);
    hybridMode = 0;
    fork::camera_delta::begin(2, true);
    near(timebase.elapsed, 0);
    for (int hz : {30, 60, 90, 100, 120, 0})
        for (float direction : {-1.0f, 1.0f}) turn(hz, direction);
    stepAt(10, 4);
    near(elapsed(), .25); // stall
    stepAt(10.01, 4);
    near(elapsed(), .30);
    stepAt(11, 1);
    near(elapsed(), 0);
    stepAt(11.5, 3);
    near(elapsed(), 1.0/3);
    stepAt(11.51, 3, false);
    near(elapsed(), 0);
    stepAt(12, 4);
    synthetic = true;
    near(elapsed(), 0);
    synthetic = false;
    wwhd_t60_dt = 1; // whole-frame re-entry
    near(elapsed(), 0);
    stepAt(12.01, 3);
    wwhd_t60_pad.stick[2] = .8f;
    beginFrame();
    assert(liveAim());
    wwhd_t60_pad.stick[2] = 0;
    assert(liveAim()); // no rollback on a mid-frame release
    beginFrame();
    assert(!liveAim());
    Remainder wrap;
    wrap.save(4, 180.002f, -32768, -32768);
    near(wrap.take(5, -32768), .002, .00003);
    near(wrap.take(5, -100), 0);
    near(wrap.take(6, -32768), 0);
    fork::cam_release::State release{};
    near(fork::cam_release::step(release, true, 2, 1.25, 4), 1);
    for (int i = 1; i <= 12; ++i) {
        const double t = 2 + i * .30;
        float w = fork::cam_release::step(release, false, t, t - .75, 4);
        if (i < 3) near(w, 1);
    }
    near(release.w, 0);
    puts("Camera delta, angle carry, gyro separation and release passed.");
}
