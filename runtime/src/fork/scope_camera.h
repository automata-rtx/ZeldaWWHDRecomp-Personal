// SPDX-License-Identifier: MPL-2.0
// FORK: included by mods/camera.cpp. Offsets from d_camera.h and SubjectWork.
#pragma once
#include "scope_aim.h"
#include "scope_settings.h"

namespace fork::scope {
inline bool active(uint32_t cam) {
    if ((!precision() && !fov()) || !orientationAllowed || ld32(cam + 0x124) != 0 ||
        ld32(cam + 0x13C) != 14 || !ld8(cam + 0x100) || ld32(cam + 0x37C) != 0x5355424A)
        return false;
    const uint32_t gi = GD(0x1046F0B0);
    const auto message = ld8(gi + GI(mods::playctx::kMesgStatus));
    if ((message && message != 11) || ld8(gi + GI(mods::playctx::kScopeMesgStatus)) != 11 ||
        ld8(gi + GI(mods::playctx::kEventMode)) ||
        !ld32(cam + 0x128) || ld32(cam + 0x128) != ld32(gi + GI(mods::playctx::kPlayer))) return false;
    const bool locked = (ld32(cam + 0x510) & 0x2000000) ||
                        (ld32(cam + 0x130) != 0xFFFFFFFF && ld32(cam + 0x12C));
    const auto style = ld32(cam + 0x384);
    return eligible(ld32(gi + GI(mods::playctx::kPlayerStatus0)), ld32(gi + GI(mods::playctx::kPlayerStatus1)),
                    ld16(GD(0x1004487C) + style * 0x84 + 0x80), locked);
}

struct Camera {
    uint32_t body = 0;
    Input input;
    Turn turn;
    Pose pose{};
    float yawMax = 0, pitchMax = 0;
    bool direct = false, unlocked = false;
    int16_t added = 0;
    void begin(uint32_t cam) {
        if (body != cam) *this = {};
        body = cam;
        direct = unlocked = false;
    }
    // Called from the gyro branch only, before dt correction and mouse injection.
    float sample(uint32_t cam, float& x, float& y, float speed, float native, float yaw, float pitch) {
        motion::Aim a;
        uint64_t serial;
        if (!active(cam) || !motion::precision_vpad(a, &serial) || !(native > 0)) return native;
        direct = precision();
        if (direct) {
            if (serial != input.last && serial != input.last + 1) turn.valid = false;
            input.take(serial, a.yaw, a.pitch, x, y);
            yawMax = yaw;
            pitchMax = pitch;
        }
        if (!fov() || (ld32(GD(0x1046F0B0) + GI(mods::playctx::kPlayerStatus1)) & 0x100000))
            return native; // selfie has fixed FOV and no zoom
        const float k = gain(speed, native, ldf32(cam + 0x60), ldf32(cam + 0x3A0));
        // CalcSubjectAngle applies native later. Preserve its stick, mouse and pitch limits.
        x *= k / native;
        y *= k / native;
        return k;
    }
    void finish(uint32_t cam) {
        if (!direct || !unlocked || body != cam) {
            turn.valid = false;
            return;
        }
        // The free branch eased with factor one. Remove the game's integer offset
        // to recover the exact base, including the selfie camera's -0x1500.
        const bool selfie = (ld32(GD(0x1046F0B0) + GI(mods::playctx::kPlayerStatus1)) & 0x100000) != 0;
        const int16_t base = int16_t(ld16(cam + 0x42) - added - (selfie ? 0x1500 : 0));
        pose = turn.advance(ld32(cam + 0x384) | (selfie ? 0x80000000u : 0),
                            base, yawMax * ldf32(cam + 0x388), pitchMax * ldf32(cam + 0x38C));
        st16(cam + 0x42, Pose::quantize(pose.u));
        st16(cam + 0x40, Pose::quantize(pose.v));
        // Publish the unrounded eye before Run's wall/water checks. The resulting
        // view goes to both the renderer and Picto capture.
        float center[3], eye[3];
        for (int i=0; i<3; ++i) center[i] = ldf32(cam + 0x44 + 4*i);
        pose.eye(ldf32(cam + 0x3C), center, eye);
        for (int i=0; i<3; ++i) stf32(cam + 0x50 + 4*i, eye[i]);
    }
};
inline Camera cameras[2];
inline Camera& camera(uint32_t cam) { return cameras[ld32(cam + 0x120) == 1]; }
} // namespace fork::scope
