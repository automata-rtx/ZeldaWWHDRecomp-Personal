// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "../mods/camera_mouse.h"

namespace motion {
// CalcSubjectAngle applies a fraction of a stick rate on each logic step.
// The GamePad orientation difference is already an angle for this step.
// Invert only the factors the game will apply to this caller. The camera's
// own yaw is an offset, while Link's yaw and both pitch paths accumulate.
inline void gyro_step_input(float& x, float& y, float dt, bool camera_call) {
    if (!(dt > 0.0f && dt < 1.0f)) return;
    const auto rate = mods::camera_mouse::step_speeds(1.0, dt, camera_call);
    x = static_cast<float>(x / rate.yaw);
    y = static_cast<float>(y / rate.pitch);
}
} // namespace motion
