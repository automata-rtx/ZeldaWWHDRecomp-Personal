// FORK: synthetic motion checks, no game data or renderer required.
#pragma once
#include <cassert>
#include <cmath>
#include "interp_camera.h"
#include "fork/cam_release.h"
#include "fork/link_root.h"
#include "fork/link_hands.h"
#include "fork/motion.h"
#include "fork/wall_climb.h"
#include "t60/t60.h"

namespace fork {
inline void test_orbit_up() {
    // Look down at a steep pitch. The newest manual yaw leads the delayed
    // view. A level camera's up vector has no component along screen right.
    const interp::camera::CamState a{{0, 90, 30}, {}, {0, 1, 0}, 55, 123};
    auto b = a;
    b.eye[0] = 6;
    for (int n : {2, 3, 4}) {
        for (int i = 1; i < n; ++i) {
            const float t = float(i) / n;
            auto v = interp::camera::blend(a, b, t, false);
            v.eye[0] = 12;
            auto roll = [&] { return v.eye[2] * v.up[0] - v.eye[0] * v.up[2]; };
            assert(std::fabs(roll()) > 1.f);
            cam_smooth::finish_up(a.up, b.up, t, v.eye, v.center, v.up);
            assert(std::fabs(roll()) < 1e-4f && v.up[1] > 0 && v.bank == 123);
            assert(std::fabs(v.up[0] * v.eye[0] + v.up[1] * v.eye[1] + v.up[2] * v.eye[2]) < 1e-4f);
        }
    }
    float up[] = {0, 0, -1};
    const float overhead[] = {0, 90, 0};
    cam_smooth::finish_up(a.up, b.up, 0.5f, overhead, a.center, up);
    assert(up[0] == 0 && up[1] == 0 && up[2] == -1);
    const float custom[] = {1, 0, 0};
    cam_smooth::finish_up(custom, custom, 0.5f, a.eye, a.center, up);
    assert(up[0] == 1 && up[1] == 0 && up[2] == 0);
}

inline void test_wall_climb() {
    wall_climb::State s;
    assert(!s.request(1, 0, 0x30)); // ordinary ledge
    assert(!s.request(1, 1, 0x39)); // ladder
    assert(s.request(1, 2, 0x3d));
    assert(s.request(1, 3, 0x3f));
    assert(s.request(1, 4, 0x40));
    assert(s.request(1, 5, 0x30) && s.request(1, 6, 0x30));
    assert(!s.request(1, 7, 6));
    assert(!s.request(1, 8, 0x30));
    assert(s.request(1, 9, 0x3e));
    assert(!s.request(2, 10, 0x30));
    assert(s.request(2, 11, 0x3f));
    assert(!s.request(2, 14, 0x30));
    // A checked step can release a pair, including after a held step.
    // Missing evidence on the next boundary immediately restores the hold.
    for (uint32_t start : {0x3du, 0x3eu}) {
        wall_climb::State entry;
        assert(!entry.request(3, 18, start, true));
        assert(entry.request(3, 19, start, false));
        assert(!entry.request(3, 20, start, true));
        assert(entry.request(3, 21, 0x30, false));
        assert(!entry.request(3, 23, 0x30, false));
    }
    assert(!s.request(3, 20, 0x3d, true));
    assert(!s.request(3, 21, 0x3f, true));
    assert(s.request(3, 22, 0x40, false));
    assert(!s.request(3, 23, 0x40, true));
    assert(!s.request(3, 24, 0x30, true));
    assert(s.request(3, 25, 0x30, false));
    assert(!s.request(4, 26, 0x30, false));
    // Follow the actual runtime hold table through approach, wall, handoff,
    // release and an unrelated ledge. Holding never affects other actors.
    const auto saved = wwhd_t60_frame;
    for (int n : {2,3,4}) {
        const unsigned actions[]{6, 0x3d, 0x3f, 0x40, 0x30, 0x30, 6, 6, 0x30, 6};
        for (unsigned j = 0; j < std::size(actions); ++j) {
            wwhd_t60_frame = 100*n + j;
            const bool held = j >= 2 && j <= 6;
            for (int step = 1; step <= n; ++step) {
                assert(bool(wwhd_t60_held(10)) == held);
                assert(!wwhd_t60_held(11));
                if (step == n && s.request(10, wwhd_t60_frame, actions[j]))
                    wwhd_t60_hold30_request(10);
                assert(bool(wwhd_t60_held(10)) == held);
            }
        }
    }
    wwhd_t60_frame = saved;
}

inline void test_circles() {
    for (int n : {2,3,4}) for (double step : {-0.32, -0.13, 0.13, 0.32}) {
        auto point = [step](double t) {
            return std::array<float, 3>{float(45 * std::cos(step*t)), 12, float(45 * std::sin(step*t))};
        };
        link_root::State root;
        for (int j = 0; j < 64 * n; ++j) {
            const double t = double(j) / n;
            const auto pos = point(t);
            link_root::record(root, 1, 1, t, pos.data());
            if (j < 2*n || j % n == n-1) continue;
            const double start = j / n - 1, w = t - 1 + 1.0/n;
            const float f = float(w - start);
            const auto before = point(start-1), a = point(start), b = point(start+1), want = point(w);
            float d[3], center[3], eye[3];
            assert(link_root::offset(root,w,false,d));
            const auto stepPos = point(w);
            for (int k = 0; k < 3; ++k) assert(std::abs(stepPos[k]+d[k]-want[k]) < 2e-5);
            assert(link_root::offset(root,w,true,d));
            for (int k = 0; k < 3; ++k) {
                center[k] = a[k] + (b[k] - a[k])*f;
                eye[k] = center[k];
                assert(std::abs(center[k] + d[k] - want[k]) < 2e-5);
            }
            eye[1] += 25;
            auto e0 = before, ea = a, eb = b;
            e0[1] = ea[1] = eb[1] = 37;
            cam_smooth::apply(e0.data(), ea.data(), eb.data(), before.data(), a.data(), b.data(),
                              start-1, start, start+1, f, eye, center);
            for (int k = 0; k < 3; ++k) {
                assert(std::abs(center[k] - want[k]) < 2e-5);
                assert(std::abs(eye[k] - center[k] - (k == 1 ? 25 : 0)) < 2e-5);
            }
        }
    }
    const float p0[] = {-5, 0, 0}, a[] = {0, 0, 0};
    for (auto b : {std::array<float,3>{0,0,0}, {-5,0,0}, {0,0,5}, {10,0,0}, {1,0,1}}) {
        float d[3];
        cam_smooth::path_offset(p0,a,b.data(),0,1,2,.5f,d);
        for (int k=0;k<3;k++) assert(d[k] == cam_smooth::axis_offset(p0[k],0,b[k],0,1,2,.5f));
    }
}

inline void test_wrist_slots() {
    link_hands::Wrists wrists{};
    uint32_t raw[13 * 12]{}, body[13 * 12]{}, hands[11 * 12]{}, out[11 * 12]{};
    for (unsigned j : {8u, 12u}) {
        for (unsigned k = 0; k < 12; ++k) {
            raw[j * 12 + k] = j * 12 + k;
            body[j * 12 + k] = 1000 + j * 12 + k;
        }
    }
    wrists.record(1, 2, 3, 7.25, raw, body, 13);
    for (unsigned l = 1; l <= 6; ++l) for (unsigned r = 7; r <= 10; ++r) {
        std::memset(hands, 0, sizeof hands);
        std::memset(out, 0, sizeof out);
        std::memcpy(hands + 12 * l, raw + 12 * 8, 48);
        std::memcpy(hands + 12 * r, raw + 12 * 12, 48);
        wrists.apply(1, 2, 3, 7.5, hands, out, 11);
        wrists.apply(1, 3, 3, 7.25, hands, out, 11);
        wrists.apply(1, 2, 3, 7.25, hands, out, 10);
        for (auto word : out) assert(word == 0);
        wrists.apply(1, 2, 3, 7.25, hands, out, 11);
        assert(std::memcmp(out + 12 * l, body + 12 * 8, 48) == 0);
        assert(std::memcmp(out + 12 * r, body + 12 * 12, 48) == 0);
        for (unsigned i = 0; i < 132; i++)
            if (i / 12 != l && i / 12 != r) assert(out[i] == 0);
    }
    wrists.owner = 0;
    std::memset(out, 0, sizeof out);
    wrists.apply(1, 2, 3, 7.25, hands, out, 11);
    for (auto word : out) assert(word == 0);
}

inline void test_motion() {
    test_wrist_slots();
    for (bool smoothing : {false, true}) {
        motion::smoothFreeCamera.store(smoothing);
        assert(motion::stable_base(false, false, true) == smoothing);
        assert(!motion::stable_base(false, false, false));
        assert(motion::stable_base(true, false, false));
        assert(motion::stable_base(false, true, false));
    }
    test_wall_climb();
    test_circles();
    test_orbit_up();
    for (int n : {2, 3, 4}) {
        cam_release::State release;
        assert(cam_release::step(release, true, 1, 1.0 / n, n) == 1);
        for (int i = 1; i < n - 1; ++i)
            assert(cam_release::step(release, false, 1.0 + double(i) / n, double(i + 1) / n, n) == 1);
        for (int i = 0; i <= 2 * n; ++i)
            cam_release::step(release, false, 2.0 + double(i - 1) / n, 1.0 + double(i) / n, n);
        assert(!release.tail && release.w == 0);

        link_root::State root;
        motion::Poses poses;
        for (int i = 0; i <= 2 * n; ++i) {
            const double t = double(i) / n;
            const float pos[] = {t == 2 ? 24.f : 0.f, 0.f, 0.f};
            link_root::record(root, 1, 1, t, pos);
            poses.emplace_back(t, motion::Pose{6, float(i)});
        }
        assert(!motion::held_pose(poses, 1, 2));
        assert(motion::stride_pose(poses, 1, 2, true));
        assert(!motion::stride_pose(poses, 2, 3, true));
        for (unsigned action : {4u, 6u, 7u, 9u, 10u}) {
            auto stride = poses;
            for (auto& [time, pose] : stride) pose.action = action;
            assert(motion::stride_pose(stride, 1, 2, true) == (action == 6 || action == 7 || action == 9));
            for (auto& [time, pose] : stride) pose.frame = 1;
            assert(!motion::stride_pose(stride, 1, 2, true));
        }
        assert(!motion::stride_pose({{1, {6, 1}}, {2, {6, 2}}}, 1, 2, true));
        poses[n + 1].second.frame = poses[n].second.frame;
        assert(motion::held_pose(poses, 1, 2));
        poses[n + 1].second.action = 10;
        assert(!motion::held_pose(poses, 1, 2));
        assert(!motion::stride_pose(poses, 1, 2, true));
        float a[3], b[3];
        for (int i = 1; i < n; ++i) {
            const double f = double(i) / n;
            assert(link_root::offset(root, 1 + f, false, a));
            assert(link_root::offset(root, 1 + f, true, b));
            // A held step and a pre-blended pose must end up at the same place.
            assert(std::abs(a[0] - (24 * f + b[0])) < 1e-4);
            assert(a[0] > 0 && a[0] < 24);
        }
        assert(!link_root::offset(root, 2, false, a));
        const float warp[] = {1000, 0, 0};
        link_root::record(root, 1, 1, 3, warp);
        assert(!link_root::offset(root, 2.5, false, a));
        link_root::record(root, 1, 2, 3, warp);
        assert(root.steps.size() == 1);
    }
}
}  // namespace fork
