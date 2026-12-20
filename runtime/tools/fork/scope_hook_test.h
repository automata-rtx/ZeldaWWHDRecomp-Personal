// SPDX-License-Identifier: MPL-2.0
// Windows fixture for cannon_mouse_test.cpp. Only the guest and VPAD source
// are mocked. camera.cpp owns the subject hook and all three injection sites.
#pragma once

namespace scope_test {
using namespace mods::playctx;
constexpr uint32_t cam = kCamBase + 0x2000, pad = kCamBase + 0x4000;
constexpr uint32_t gi = 0x1046F0B0, selfieBit = 0x100000;
constexpr float speed = 1.f / 16, native = speed * .75f;
constexpr float rawX = .25f, rawY = -.125f;
constexpr double ease = .45;
static bool available = true;
static uint64_t serial = 0;
static int reads = 0;
static double easeU, easeV;
// At native zoom, 30 * native * range * 65536 / 360 is 16384 for
// yaw and 8192 for pitch. Both inputs are exactly representable.
constexpr motion::Aim sample{-1.3125f / 16384, -.375f / 8192};

static void subject(Cpu* c) {
    const bool selfie = (ld32(gi + kPlayerStatus1) & selfieBit) != 0;
    const float stick = ldf32(ld32(0x101F5088) + 0x138);
    c->r[27] = cam;
    c->r[31] = selfie;
    c->f[31].ps0 = speed;
    c->f[28].ps0 = 64;
    c->f[27].ps0 = 32;
    c->f[22].ps0 = rawX;
    c->f[0].ps0 = rawY;
    if (std::abs(stick) > .1f) {
        // Full horizontal stick bypasses the gyro branch in CalcSubjectAngle.
        c->f[22].ps0 = stick;
        c->f[0].ps0 = 0;
    } else {
        site_02506CEC(c);
    }
    const float x = c->f[22].ps0, y = c->f[0].ps0;
    stf32(cam + 0x388, -x * native);
    stf32(cam + 0x38C, ldf32(cam + 0x38C) + (selfie ? -y : y) * native);
    st8(cam + 0x381, 0);
    // Stand in for the game's integer angle conversion and free-view ease.
    // procScope follows the previous heading. Selfie subtracts 0x1500
    // from angU before adding it to the player's base yaw.
    const int offset = selfie ? 0x1500 : 0;
    const int oldU = int16_t(ld16(cam + 0x42));
    const int base = oldU + offset;
    const int angU = int(64 * ldf32(cam + 0x388) * 65536 / 360) - offset;
    const int angV = int(32 * ldf32(cam + 0x38C) * 65536 / 360);
    const int oldV = int16_t(ld16(cam + 0x40));
    c->f[1].ps0 = ease;
    site_02508380(c);
    easeV = c->f[1].ps0;
    st16(cam + 0x40, oldV + int((angV - oldV) * easeV));
    st16(c->r[1] + 8, angU);
    st16(c->r[1] + 0x12, base + angU - oldU);
    c->f[1].ps0 = ease;
    site_025083C4(c);
    easeU = c->f[1].ps0;
    st16(cam + 0x42, oldU + int(int16_t(ld16(c->r[1] + 0x12)) * easeU));
    // Marker for an untouched guest eye, overwritten only by direct gyro.
    for (int i = 0; i < 3; ++i) stf32(cam + 0x50 + 4*i, 99);
}

static Cpu turn(bool fresh = true) {
    if (fresh) ++serial;
    ++clock_step;
    reads = 0;
    easeU = easeV = 0;
    st8(cam + 0x381, 1);
    Cpu c{};
    c.r[1] = kCamBase + 0x6000;
    c.r[3] = cam;
    hook_025071FC(&c);
    return c;
}

static void check_eye(double u, double v) {
    assert(reads == 1 && easeU == 1 && easeV == 1);
    assert(int16_t(ld16(cam + 0x42)) == std::round(u));
    assert(int16_t(ld16(cam + 0x40)) == std::round(v));
    // Recover both angles independently from the published Cartesian eye.
    const double x = ldf32(cam + 0x50) - 1, y = ldf32(cam + 0x54) + 2, z = ldf32(cam + 0x58) - 3;
    const double units = 32768 / std::acos(-1.);
    // At radius 128, one float ULP at the largest component (131) is
    // 2^-16, or 0.00125 angle units. Allow two ULPs for storage and math.
    assert(std::abs(std::hypot(x, y, z) - 128) < 2./65536);
    assert(std::abs(std::atan2(x, z) * units - u) < .0025);
    assert(std::abs(std::atan2(y, std::hypot(x, z)) * units - v) < .0025);
}

static void untouched(const Cpu& c, double x = rawX, double y = rawY) {
    assert(c.f[22].ps0 == x && c.f[0].ps0 == y);
    assert(easeU == ease && easeV == ease);
    for (int i = 0; i < 3; ++i) assert(ldf32(cam + 0x50 + 4*i) == 99);
}

static void run() {
    using namespace fork::scope;
    clock_step += 20; // expire the mouse look grace period
    map(0x101F0000, 0x10000);
    st32(0x101F5088, pad);
    st32(gi + kPlayer, kLinkBase);
    st8(gi + kScopeMesgStatus, 11);
    st8(gi + kEventMode, 0);
    st32(cam + 0x128, kLinkBase);
    st32(cam + 0x130, 0xFFFFFFFF);
    st32(cam + 0x13C, 14);
    st8(cam + 0x100, 1);
    st32(cam + 0x37C, 0x5355424A);
    st32(cam + 0x384, 1);
    st16(0x1004487C + 0x84 + 0x80, 0x10);
    stf32(cam + 0x770, .5);
    stf32(cam + 0x390, .5);
    stf32(cam + 0x60, 30);
    stf32(cam + 0x3A0, 60);
    stf32(cam + 0x3C, 128);
    stf32(cam + 0x44, 1);
    stf32(cam + 0x48, -2);
    stf32(cam + 0x4C, 3);
    orientationAllowed = true;
    const auto reset = [](uint32_t st0, uint32_t st1) {
        st32(gi + kPlayerStatus0, st0);
        st32(gi + kPlayerStatus1, st1);
        st32(cam + 0x40, 0);
        stf32(cam + 0x38C, 0);
    };
    reset(kSt0Telescope, 0);
    untouched(turn()); // defaults off
    assert(reads == 0);

    // tan(15 degrees) / tan(30 degrees) = 2 sqrt(3) - 3. The guest
    // still applies its 0.75 slowdown. FOV replaces it exactly once.
    const double ratio = (2 * std::sqrt(3.) - 3) / .75;
    gyroFov = true;
    const Cpu scaled = turn();
    assert(reads == 1 && easeU == ease && easeV == ease && ldf32(cam + 0x50) == 99);
    assert(std::abs(scaled.f[22].ps0 / rawX - ratio) < 2e-7);
    assert(std::abs(scaled.f[0].ps0 / rawY - ratio) < 2e-7);
    precisionGyro = true;
    reset(kSt0Telescope, 0);
    turn();
    check_eye(1.3125 * ratio, .375 * ratio);
    gyroFov = false;

    for (unsigned view = 0; view < 3; ++view) {
        reset(view == 0 ? kSt0Telescope : 0, view == 0 ? 0 : kSt1PictoAim | (view == 2 ? selfieBit : 0));
        const double pitch = view == 2 ? -.375 : .375;
        for (int i = 1; i <= 5; ++i) {
            turn();
            check_eye(i * 1.3125, i * pitch);
            if (i == 2) {
                turn(false); // a second read of the same VPAD rotation
                check_eye(i * 1.3125, i * pitch);
            }
        }
    }
    gyroFov = true;
    stf32(pad + 0x138, 1);
    untouched(turn(), 1, 0);
    assert(reads == 0);
    stf32(pad + 0x138, 0);
    reset(kSt0Telescope, 0);
    st32(cam + 0x130, 7);
    st32(cam + 0x12C, kLinkBase + 0x1000);
    untouched(turn());
    st32(cam + 0x130, 0xFFFFFFFF);
    st32(cam + 0x12C, 0);
    st8(gi + kScopeMesgStatus, 0);
    untouched(turn());
    st8(gi + kScopeMesgStatus, 11);
    orientationAllowed = false;
    untouched(turn());
    orientationAllowed = true;
    available = false;
    untouched(turn());
    assert(reads == 1);
    available = true;
    reset(kSt0BowAim, 0);
    untouched(turn());
    reset(0, kSt1PictoAim);
    turn();
    check_eye(1.3125 * ratio, .375 * ratio);
    precisionGyro = gyroFov = false;
    untouched(turn());
    orientationAllowed = false;
    puts("Scope gyro hook: telescope, Picto Box, selfie, fractional eye, FOV and input gates PASS");
}
} // namespace scope_test
