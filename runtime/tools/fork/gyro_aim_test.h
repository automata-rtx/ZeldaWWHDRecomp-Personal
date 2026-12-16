// Included by motion_test.cpp for its VirtualPad and Game matrix reader.
#pragma once
#include "fork/gyro_aim.h"

static void test_gyro_step_input() {
    // One second of the same physical rotation. Sample each step through
    // the actual virtual pad. Model the two CalcSubjectAngle consumers
    // independently of camera_mouse::step_speeds.
    auto turn = [](int steps, bool camera, bool vertical, float sensitivity, bool correct) {
        VirtualPad pad;
        Game game;
        Tuning tuning;
        tuning.sensitivity_x = tuning.sensitivity_y = sensitivity;
        game.frame(pad.vpad());
        float total = 0;
        for (int frame = 0; frame < 30; ++frame) {
            const int n = steps ? steps : 1 + frame % 4;
            const float dt = 1.0f / n;
            for (int step = 0; step < n; ++step) {
                const float angle = kDeg * dt;
                pad.turn(dt / 30, tuning.apply(vertical ? Aim{0, angle} : Aim{angle, 0}));
                game.yaw = game.pitch = 0;
                game.frame(pad.vpad());
                float x = game.yaw, y = game.pitch;
                if (correct) motion::gyro_step_input(x, y, dt, camera);
                total += vertical ? y * dt : x * (camera ? 1.0f : dt);
            }
        }
        return total;
    };
    for (bool camera : {false, true}) {
        for (bool vertical : {false, true}) {
            for (float gain : {0.5f, 1.0f, 2.0f}) {
                const float base = turn(1, camera, vertical, gain, false);
                assert(std::fabs(base) > 1);
                for (int n : {1, 2, 3, 4, 0}) {
                    const float ratio = turn(n, camera, vertical, gain, true) / base;
                    assert(close_to(ratio, 1, 0.001f));
                }
                const float before = turn(4, camera, vertical, gain, false) / base;
                assert(close_to(before, camera && !vertical ? 1.0f : 0.25f, 0.001f));
            }
        }
    }
    // Held actors run at dt=1 even during a high-rate frame.
    float x = -0.25f, y = -0.5f;
    motion::gyro_step_input(x, y, 1.0f, false);
    assert(x == -0.25f && y == -0.5f);
    motion::gyro_step_input(x, y, 0.25f, true);
    assert(x == -0.25f && y == -2.0f);
}
