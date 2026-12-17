// SPDX-License-Identifier: MPL-2.0
// Offline camera() integration. Run with tests/hybrid_orbit.ps1.
// The guest, clock and input services are synthetic.
#include "fork/cam_floor.h"
#include "fork/cam_release.h"
#include "fork/cam_smooth.h"
#include "fork/hybrid.h"
#include "fork/hybrid_camera.h"
#include "fork/motion.h"
#include <numbers>
#include <optional>
#include <unordered_map>
#include <vector>

namespace hy = fork::hybrid;
namespace hc = fork::hybrid_camera;
namespace draw = t60::draw;
using interp::camera::CamState;
using interp::camera::Shake;
constexpr uint32_t cam = 0x1000;
struct {
    float stick[4];
} wwhd_t60_pad;
constexpr uint32_t GD(uint32_t x) { return x; }
constexpr uint32_t GI(uint32_t x) { return x; }
uint8_t ld8(uint32_t) { return 0; }
uint32_t ld32(uint32_t addr) { return addr == cam + 4 ? 1 : 0; }
int wwhd_t60_held(uint32_t) { return 0; }
namespace mods {
// Stick only. mods::step() counts full 30 Hz frames.
int frame, lastManual;
bool camera_turned_by_player() { return frame <= lastManual + 2; }
bool manual_camera_without_gesture() { return camera_turned_by_player(); }
} // namespace mods
namespace t60 {
double stamp;
uint64_t tick;
int n;
int selected_n() { return n; }
bool active() { return n > 1; }
double step_time() { return stamp; }
uint64_t steps_run() { return tick; }
} // namespace t60
namespace fork::hybrid_camera {
int polls;
std::optional<Sample> pending;
std::optional<Sample> live(const Observation&) {
    ++polls;
    return pending;
}
} // namespace fork::hybrid_camera
namespace t60::draw {
uint32_t wwhd_t60_steps=2,wwhd_t60_tick30,wwhd_t60_step_counter,checkedKey,checkedStamp;
constexpr uint32_t kProfName=0xe;
uint16_t ld16(uint32_t p){return p==cam+kProfName?0x1dc:0;}
bool wwhd_t60_latch_pending(uint32_t key,uint32_t stamp){return key==checkedKey && stamp==checkedStamp;}
constexpr bool g_rot_newest = true, g_cam_held_nc = false, g_cam_frameend_nc = false;
constexpr uint32_t kProcId = 4, kLegPlayer = 0x5B34;
uint64_t g_pass;
bool align_on() { return true; }
bool converted(uint32_t proc) { return proc == cam; }
void log_draw(...) {}
#include "camera.inc"
} // namespace t60::draw

static int failures;
static void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

static void reset(int hz, int legacy = 0) {
    draw::g_cams.clear();
    draw::g_exec.clear();
    hy::current = legacy ? 0 : hz;
    ++hy::generation;
    hy::window.rate = hz;
    t60::n = legacy ? legacy : 2;
    mods::lastManual = -3;
    hc::observed = {};
    hc::pending.reset();
    hc::polls = 0;
}

// A horizontal orbit at 120 degrees/s. The centre travels two units per 30 Hz frame.
static CamState pose(double t) {
    const double a = 4 * t * std::numbers::pi / 180;
    return {{float(2 * t - 100 * std::sin(a)), 0, float(100 * std::cos(a))}, {float(2 * t), 0, 0}, {0, 1, 0}, 50, 0};
}
static double yaw(const CamState& s) {
    return std::atan2(double(s.center[0]) - s.eye[0], double(s.eye[2]) - s.center[2]) * 180 / std::numbers::pi;
}

// On this constant-radius arc the two full-frame chords have equal
// length. Their difference points along the earlier radius with magnitude
// 2(1-cos theta) in radii. The aligned base adds that Hermite tangent
// correction to the arc before normalizing. Compute its angle directly.
static double alignedYaw(double world) {
    constexpr double rad = std::numbers::pi / 180;
    const double f = world - std::floor(world);
    const double k = 2 * (1 - std::cos(4 * rad)) * f * (1 - f) * (1 - f);
    return 4 * world - std::atan2(k * std::sin(4 * rad * f), 1 + k * std::cos(4 * rad * f)) / rad;
}

// Float eye/centre and angle round trips measured below 8e-6 degrees
// on the steady controls. Allow about five float ULPs at 42 degrees.
constexpr double angleEps = 2e-5;

enum class Tag { orbit, missing, incomplete, wrongBody, wrongEpoch };
static CamState render(double t, double world, CamState cur, Tag tag, float stick = 1, Shake shake = {}) {
    ++draw::g_pass;
    hy::gamePass = draw::g_exec.empty() || t != t60::stamp;
    if (hy::step()) {
        t60::stamp = t;
        ++t60::tick;
        draw::wwhd_t60_tick30 = std::floor(t)==t;
        ++draw::wwhd_t60_step_counter;
        draw::g_exec[cam] = {t, draw::g_pass, 1,draw::tracked_view(cam)};
        wwhd_t60_pad.stick[2] = stick;
        mods::frame = int(t);
        if (tag == Tag::orbit) mods::lastManual = mods::frame;
        // A missed hook leaves the previous tick's observation in place.
        if (tag != Tag::missing) {
            hc::observed = {};
            hc::observed.epoch = hy::epoch();
            hc::observed.tick = t60::tick;
            hc::observed.body = cam + 0x248;
            hc::observed.sample.stick.x = stick;
            if (tag != Tag::incomplete) hc::observed.sample.view = hc::View::orbit;
            if (tag == Tag::wrongBody) ++hc::observed.body;
            if (tag == Tag::wrongEpoch) --hc::observed.epoch;
        }
    }
    CamState out{};
    const int before = hc::polls;
    if (!draw::camera(cam, cur, shake, world, out)) {
        check(false, "camera declined a converted draw");
        return out;
    }
    const auto& history = draw::g_cams.at(cam);
    check(history.newest_time == t && draw::same_cam(history.newest, cur), "preview replaced the executed pose");
    if (!hy::step() && history.steps.back().first == t)
        check(draw::same_cam(history.steps.back().second.s, cur), "display changed recorded camera history");
    if (hy::step() || !hy::active() || tag != Tag::orbit)
        check(hc::polls == before, "polled live input without an eligible display observation");
    return out;
}

struct Draw {
    double world, angle;
};
// One full five-frame cycle, including a fractional 144 Hz window. Check
// every deadline independently of Window and reject a missing prefix/tail.
enum class Result { ok, incomplete, repeated, drift };
static Result measure(const std::vector<Draw>& trace, int hz, std::optional<double> lead, bool report = false) {
    if (int(trace.size()) != hz / 6) return Result::incomplete;
    int repeats = 0;
    double worst = 0;
    for (size_t i = 0; i < trace.size(); ++i) {
        const auto [world, angle] = trace[i];
        const double deadline = 5 + (i + 1) * 30. / hz;
        if (!(std::abs(world - deadline) < 6e-8)) return Result::incomplete; // float pass fraction
        if (i && std::abs(angle - trace[i - 1].angle) < angleEps) ++repeats;
        if (!std::isfinite(angle)) return Result::drift;
        const double target = lead ? 4 * (deadline + *lead) : alignedYaw(deadline);
        worst = std::max(worst, std::abs(angle - target));
    }
    if (report) std::printf("%zu draws, %d repeated yaw, max error %.8g deg\n", trace.size(), repeats, worst);
    if (repeats) return Result::repeated;
    return worst < angleEps ? Result::ok : Result::drift;
}

static void steady(const char* name, Tag tag, int hz, int legacy = 0, bool whole = false) {
    reset(hz, legacy);
    std::vector<Draw> trace;
    int remainder = 0;
    for (int frame = 1; frame <= 10; ++frame) {
        auto& w = hy::window;
        w.plan(hz, remainder);
        for (int i = 0; i < w.count; ++i) {
            const double t = frame + (legacy ? double(i) / legacy : i >= w.middle ? .5 : 0);
            const double world = frame - 1. + w.fraction(i);
            const auto out = render(t, world, pose(whole ? frame : t), whole && t != frame ? Tag::missing : tag);
            if (frame <= 5) continue; // warm both histories, then measure a full five-frame cycle
            trace.push_back({world, yaw(out)});
            check(std::abs(out.center[0] - 2 * world) < .00001, "orbit moved aligned centre");
        }
    }
    // True draws newest. Hybrid follows the world for held or unobserved
    // views and leads by one physical step for a measured 60 Hz orbit.
    std::optional<double> lead;
    if (legacy)
        lead = 1 - 1. / legacy;
    else if (tag == Tag::orbit)
        lead = whole ? 0 : .5;
    std::printf("%s %d Hz: ", name, hz);
    const auto result = measure(trace, hz, lead, true);
    check(result == Result::ok, result == Result::incomplete ? "incomplete display coverage" : name);
    if (!legacy && !whole && tag == Tag::orbit && hz == 120 && trace.size() == 20) {
        check(hc::polls > 0, "never requested a live orbit sample");
        const auto second = trace[1];
        trace[1].angle = trace[0].angle;
        check(measure(trace, hz, lead) == Result::repeated, "accepted duplicate angle at advancing time");
        trace[1] = second;
        trace.pop_back();
        check(measure(trace, hz, lead) == Result::incomplete, "accepted truncated orbit");
    }
}

// Keep the shake constant so the independently known displacement of
// the drawn eye can be removed without consulting either history.
static void shaken() {
    reset(120);
    const Shake k{{2, 0, -3}, {-1, 0, 1}, 2, 4, true};
    for (double t = 1; t <= 5; t += .5) {
        auto cur = pose(t);
        cur.eye[0] += 2;
        cur.eye[2] -= 3;
        cur.center[0] -= 1;
        cur.center[2] += 1;
        cur.fovy += 2;
        cur.bank += 4;
        for (double w : {t - .75, t - .5}) {
            auto out = render(t, w, cur, Tag::orbit, 1, k);
            if (t < 4) continue;
            check(out.fovy == 52 && out.bank == 4 && out.center[0] == 2 * w - 1 && out.center[2] == 1,
                  "lost shake at aligned centre");
            out.eye[0] -= 2;
            out.eye[2] += 3;
            out.center[0] += 1;
            out.center[2] -= 1;
            check(std::abs(yaw(out) - 4 * (w + .5)) < angleEps, "shake contaminated measured yaw");
        }
    }
}

// At 120 Hz a real execute owns the first of two displays. Use both
// tick phases, with an existing aligned history before the first tag.
static void acquisition(double start) {
    reset(120);
    double last = 0, peak = 0;
    for (double t = 1; t <= start + 4; t += .5) {
        const auto tag = t < start || t == start + 3 ? Tag::missing : Tag::orbit;
        for (double w : {t - .75, t - .5}) {
            const double a = yaw(render(t, w, pose(t), tag));
            if (t >= start) {
                // One tag alone has no slope. Allow a gradual acquisition
                // of the half-frame lead, then drop one tag at steady speed.
                const double base = alignedYaw(w), led = 4 * (w + .5);
                const double low = t < start + 2 ? base : led;
                const double high = t == start ? base : led;
                peak = std::max(peak, a - last);
                if (!(a > last + angleEps && a >= low - angleEps && a <= high + angleEps)) {
                    std::printf("FAIL acquire %.1f, execute %.1f world %.2f: yaw %.7f -> %.7f expected %.7f..%.7f\n",
                                start, t, w, last, a, low, high);
                    ++failures;
                }
            }
            last = a;
        }
    }
    // The two degree lead is restored over six draws. Allow for
    // the small curvature correction in the aligned position.
    check(peak < 1.34, "snapped to the full lead on acquisition");
    std::printf("Acquire at %.1f: largest draw increment %.6f deg (steady 1 deg)\n", start, peak);
}

// Loss of more than one tag may change the presentation phase. The
// uninterrupted turn must still progress while the stick stays held.
static void dropout(double start) {
    reset(120);
    double last = 0;
    for (double t = 1; t <= start + 3; t += .5) {
        const auto tag = t < start || t >= start + 2 ? Tag::orbit : Tag::missing;
        for (double w : {t - .75, t - .5}) {
            const double a = yaw(render(t, w, pose(t), tag));
            if (t >= start && !(a > last + angleEps && a <= 4 * t + angleEps)) {
                std::printf("FAIL tag loss %.1f, execute %.1f world %.2f: yaw %.7f -> %.7f\n", start, t, w, last, a);
                ++failures;
            }
            last = a;
        }
    }
}

static void release(double stop) {
    reset(120);
    for (double t = 1; t <= stop + 3; t += .5) {
        const double end = std::min(stop, t);
        const bool turning = t <= stop;
        hc::pending = hc::Sample{hc::View::orbit, {t < stop ? 1.f : 0.f, 0}, {}};
        const double a = yaw(render(t, t - .75, pose(end), Tag::orbit, turning));
        const double b = yaw(render(t, t - .5, pose(end), Tag::orbit, turning));
        if (t == stop)
            check(std::abs(a - (4 * stop - 1)) < angleEps && a < b && b < 4 * stop,
                  "live release failed to ease final display");
        if (t > stop && !(std::abs(a - 4 * stop) < angleEps && std::abs(b - 4 * stop) < angleEps)) {
            std::printf("FAIL stop %.1f, execute %.1f: yaw %.7f %.7f expected %.2f\n", stop, t, a, b, 4 * stop);
            ++failures;
        }
    }
    check(!draw::g_cams.at(cam).rel.tail && draw::g_cams.at(cam).rot_w == 0, "release tail did not retire");
}

static void cut(bool warp) {
    reset(120);
    for (double t = 1; t < 4; t += .5) {
        render(t, t - .75, pose(t), Tag::orbit);
        render(t, t - .5, pose(t), Tag::orbit);
    }
    auto shot = pose(4);
    if (warp) {
        shot.eye[0] += 1000;
        shot.center[0] += 1000;
    } else
        shot.fovy = 80;
    shot.up[0] = .25f;
    for (double w : {3.25, 3.5}) {
        const auto drawn = render(4, w, shot, Tag::orbit);
        if (!draw::same_cam(drawn, shot)) {
            std::printf("FAIL %s cut world %.2f: yaw %.7f up.x %.7f expected 16 and .25\n", warp ? "warp" : "FOV", w,
                        yaw(drawn), drawn.up[0]);
            ++failures;
        }
    }
}

static void automaticView() {
    for(int k : {0,1,2,3}) {
        reset(120,k==3 ? 2 : 0);
        render(1,1,pose(1),Tag::missing,0);
        draw::checkedKey = (0xCA600000u ^ (cam+0x248)) + (k==2);
        draw::checkedStamp = draw::wwhd_t60_step_counter + (k!=1);
        const auto actual=render(1.5,1.5,pose(1.5),Tag::missing,0);
        check(draw::same_cam(actual,pose(k==0?1.5:1)), "automatic midpoint eligibility");
        render(2,1.5,pose(2),Tag::missing,0);
        check((draw::g_cams.at(cam).steps.size()==3)==(k==0),"automatic midpoint history");
    }
    draw::checkedKey=0;
}

int main() {
    _putenv_s("WWHD_FORK_MOTION_LOG", "");
    _putenv_s("WWHD_FORK_CAM_RELEASE", "1");
    _putenv_s("WWHD_FORK_CAM_BASE", "1");
    _putenv_s("WWHD_FORK_CAM_SMOOTH", "1");
    automaticView();
    steady("True", Tag::orbit, 60, 2);
    steady("True", Tag::orbit, 120, 4);
    steady("Hybrid missing", Tag::missing, 120);
    steady("Hybrid incomplete", Tag::incomplete, 120);
    steady("Hybrid wrong body", Tag::wrongBody, 120);
    steady("Hybrid old epoch", Tag::wrongEpoch, 120);
    for (int hz : {60, 90, 120, 144, 240})
        steady("Hybrid orbit", Tag::orbit, hz);
    steady("Hybrid held midpoint", Tag::orbit, 120, 0, true);
    shaken();
    for (double phase : {4., 4.5}) {
        acquisition(phase);
        dropout(phase);
        release(phase);
    }
    cut(true);
    cut(false);
    if (!failures) std::puts("Orbit gates, acquisition, missing tag, release and cuts OK");
    return failures != 0;
}
