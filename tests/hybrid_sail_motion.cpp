// Offline King of Red Lions cloth. Exercise the guest actor, solver and normal
// builders with a synthetic rest mesh and controlled ship and weather services.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <algorithm>
#include <cmath>
#include <numbers>
#include <unordered_map>
#include "d/actor/d_a_grid.h"
#include "d/actor/d_a_grid_t60.h"
#include "SSystem/SComponent/c_lib_callsig_t60.h"
#include "hybrid_checks.h"
#include <windows.h>

static Cpu host;
static unsigned mode;
extern "C" {
void ppc_trap(Cpu*, u32) { std::abort(); }
void gmem_stack_fresh(u32 ea, u32 n, u32) { memset(ppc_ptr(ea), 0, n); }
unsigned wwhd_fork_hybrid() { return mode; }
float wwhd_t60_dt;
u32 wwhd_t60_tick30, wwhd_t60_steps, wwhd_t60_first, wwhd_t60_stepk, wwhd_t60_step_counter, wwhd_t60_frame;
u32 wwhd_t60_ismooth_peak, wwhd_t60_ismooth_overflow;
}

namespace chase {
using namespace gabi;
#include "grid_chase.inc"
} // namespace chase
void grid_cLib_addCalcAngleS2(void* p, short target, int scale, int limit) {
    chase::cLib_addCalcAngleS2(static_cast<be<s16>*>(p), target, scale, limit);
}
void grid_cLib_addCalc0(void* p, float scale, float limit) {
    chase::cLib_addCalc0(static_cast<be<float>*>(p), scale, limit);
}
void grid_cLib_addCalc2(void* p, float target, float scale, float limit) {
    chase::cLib_addCalc2(static_cast<be<float>*>(p), target, scale, limit);
}

static f32 grid_l_pos[85 * 3];
#include "grid_motion.inc"

static constexpr u32 stock = 0x11000000, paired = stock + 0x3000, ship = stock + 0x6000;
static constexpr u32 matrix = stock + 0x7000, wind = stock + 0x7100, camera = stock + 0x8000,
                     play = stock + 0x10000;
static constexpr double rad = std::numbers::pi / 32768;
static float power;
static int moves, samples, stores;
void grid_ho_move(daGrid_c* g) {
    ++moves;
    ho_move(g);
}
void* grid_getPlay() { return ppc_ptr(play); }
void* grid_dKyw_get_wind_vec() { return ppc_ptr(wind); }
float grid_dKyw_get_wind_pow() {
    ++samples;
    return power;
}
int grid_cM_atan2s(float x, float z) { return s16(std::lround(std::atan2(double(x), double(z)) / rad)); }
float grid_sqrt(float x) { return std::sqrt(x); }

static void put(cXyz* p, float x, float y, float z) {
    p->x = x;
    p->y = y;
    p->z = z;
}
void grid_PSVECAdd(cXyz* a, cXyz* b, cXyz* out) { put(out, a->x + b->x, a->y + b->y, a->z + b->z); }
void grid_PSVECSubtract(void* a, void* b, void* out) {
    auto& v = grid_vector(a);
    auto& w = grid_vector(b);
    put(&grid_vector(out), v.x - w.x, v.y - w.y, v.z - w.z);
}
void grid_cXyz____pl(void* a, cXyz* out, void* b) { grid_PSVECAdd(&grid_vector(a), &grid_vector(b), out); }
void grid_cXyz____mi(void* a, cXyz* out, cXyz* b) { grid_PSVECSubtract(a, b, out); }
void grid_cXyz____mi_2(void* a, cXyz* out, void* b) { grid_PSVECSubtract(a, b, out); }
float grid_PSVECSquareMag(cXyz* v) { return v->x * v->x + v->y * v->y + v->z * v->z; }
void grid_cXyz__outprod(cXyz* a, cXyz* out, cXyz* b) {
    put(out, a->y * b->z - a->z * b->y, a->z * b->x - a->x * b->z, a->x * b->y - a->y * b->x);
}
int grid_cXyz__normalizeRS(cXyz* v) {
    float length = std::sqrt(grid_PSVECSquareMag(v));
    if (!length)
        return 0;
    put(v, v->x / length, v->y / length, v->z / length);
    return 1;
}
void grid_cXyz__normZC(cXyz* v, cXyz* out) {
    vectorCopy(out, v);
    grid_cXyz__normalizeRS(out);
}

// The solver only composes Y rotations. Save and restore the current
// rotation around each vertex just as the matrix stack would.
struct Rotation {
    float s, c;
};
static Rotation rotation, saved;
void grid_MtxPush() { saved = rotation; }
void grid_MtxPull() { rotation = saved; }
void grid_mDoMtx_YrotS_2(void*, short a) { rotation = {sailSin(a), sailCos(a)}; }
void grid_mDoMtx_YrotM(void*, short a) {
    const float s = sailSin(a), c = sailCos(a);
    rotation = {rotation.s * c + rotation.c * s, rotation.c * c - rotation.s * s};
}
void grid_MtxPosition(cXyz* v, cXyz* out) {
    put(out, rotation.c * v->x + rotation.s * v->z, v->y, rotation.c * v->z - rotation.s * v->x);
}
void grid_setSailNormalMatrix(void* p, cXyz*) { grid_packet(p).setNrmMtx(); }
void grid_daHo_packet_c__setNrmVtx(void* p, void* out, int x, int y) {
    grid_packet(p).setNrmVtx(&grid_vector(out), x, y);
}
void grid_daHo_packet_c__setTopNrmVtx(void* p, void* out) { grid_packet(p).setTopNrmVtx(&grid_vector(out)); }
void grid_daHo_packet_c__setBackNrm(void* p) { grid_packet(p).setBackNrm(); }
void grid_DCStoreRangeNoSync(void*, int) { ++stores; }

static void setup() {
    for (u32 page : {0x10180000u, 0x101f0000u, 0x10460000u, 0x10470000u, 0x104a0000u, 0x104b0000u, stock, play})
        if (!VirtualAlloc(ppc_ptr(page), 65536, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE))
            std::abort();
    gabi::cpu = &host;
    host.r[1] = stock + 0xff00;
    grid_shipAddress() = ship;
    grid_matrixAddress() = matrix;
    gabi::at<GridPlayView>(play)->camera = camera;
    grid_hio().alphaDistance = 900.f;
    grid_hio().farAlpha = 255;
    grid_hio().nearAlpha = 50;
    grid_hio().openingStep = .4f;
    for (int a = 0; a < 65536; a += 8) {
        grid_sinCos(a).sine = float(std::sin(a * rad));
        grid_sinCos(a).cosine = float(std::cos(a * rad));
    }
    for (int i = 0; i < 85; ++i) {
        grid_l_pos[i * 3] = 0;
        grid_l_pos[i * 3 + 1] = 32 * (i / 7);
        grid_l_pos[i * 3 + 2] = i == 84 ? 96 : 32 * (i % 7);
    }
}

static auto& original = *gabi::at<daGrid_c>(stock);
static auto& live = *gabi::at<daGrid_c>(paired);
static constexpr u32 scratch = stock + 0x9000;
static auto& probe = *gabi::at<daGrid_c>(scratch);
static const char* route;
static int tick;
static double maxPosition, maxNormal, maxLength, maxGain, maxCorner, maxCornerNormal;

struct Input {
    float power = .5f, furl = 0, scale = 1, distance = 1000;
    int yaw = 0x8000, sail = 0, wind = 0;
    bool swift = false, impulse = false, forced = false, event = false;
};

static void reset(const char* name, bool opened = true) {
    route = name;
    tick = 0;
    static u32 id;
    memset(ppc_ptr(stock), 0, sizeof original);
    st32(stock + 4, ++id);
    st16(stock + 0xe, 0xab);
    original.openingStarted = original.openingGain = opened ? 1.f : 0.f;
    original.wavePhase = 0xffffe001u;
    original.twistAngle = -32000;
    original.mPacket.mAlpha = 120;
    for (int i = 0; i < 85; ++i)
        original.weights[i] = i == 84 ? 0 : 8 + i % 7;
    memcpy(ppc_ptr(paired), ppc_ptr(stock), sizeof live);
    st32(paired + 4, ++id);
}

static u32 liveStep;
static void execute(daGrid_c& a, Input in, unsigned hybrid, int n, int k) {
    mode = hybrid;
    wwhd_t60_dt = 1.f / n;
    wwhd_t60_steps = n;
    wwhd_t60_stepk = k;
    wwhd_t60_first = k == 1;
    wwhd_t60_tick30 = k == n;
    // The two reference evaluations must not spend live steps.
    wwhd_t60_step_counter = &a == &live ? ++liveStep : wwhd_t60_frame;
    power = in.power;
    put(gabi::at<cXyz>(wind), float(std::sin(in.wind * rad)), 0, float(std::cos(in.wind * rad)));
    gabi::at<GridShipView>(ship)->sailAngle = s16(in.sail);
    gabi::at<GridPlayView>(play)->alternateSail = in.swift;
    gabi::at<GridPlayView>(play)->eventRunning = in.event;
    a.current.angle.y = s16(in.yaw);
    a.current.pos.x = in.distance;
    a.furl = in.furl;
    a.scale.y = in.scale;
    if (in.forced) {
        a.mIsForceWindRelAngle = 1;
        a.mForceWindRelAngle = 0x3000;
    }
    if (in.impulse)
        a.oscillationTimer = 15;
    moves = samples = stores = 0;
    if (!a._execute())
        std::abort();
    bool run = (k == n || (hybrid == 1 && n == 2)) && in.scale >= .06f;
    bool rebuild = run && !grid_hio().freeze;
    hybridCheck("sail-motion-execute",
                moves == run && samples == rebuild && stores == 3 * rebuild && wwhd_t60_dt == 1.f / n &&
                    host.r[1] == stock + 0xff00,
                "%s %d mode %u step %d/%d moves %d wind %d stores %d dt %g", route, tick, hybrid, k, n, moves,
                samples, stores, wwhd_t60_dt);
}

static double error(double a, double b) {
    return std::isfinite(a) && std::isfinite(b) ? std::abs(a - b) : INFINITY;
}

static void compareState() {
    auto& a = live;
    auto& b = original;
    hybridCheck("sail-motion-time",
                a.wavePhase == b.wavePhase && a.twistAngle == b.twistAngle &&
                    a.relativeWindAngle == b.relativeWindAngle &&
                    a.mIsForceWindRelAngle == b.mIsForceWindRelAngle && a.waveStepSin == b.waveStepSin &&
                    a.waveStepCos == b.waveStepCos,
                "%s %d phase %u/%u twist %d/%d wind %d/%d", route, tick, u32(a.wavePhase), u32(b.wavePhase),
                int(a.twistAngle), int(b.twistAngle), int(a.relativeWindAngle), int(b.relativeWindAngle));
    hybridCheck("sail-motion-fade", a.mPacket.mAlpha == b.mPacket.mAlpha, "%s %d alpha %d/%d", route, tick,
                int(a.mPacket.mAlpha), int(b.mPacket.mAlpha));
    hybridCheck("sail-motion-opening",
                a.openingTimer == b.openingTimer && a.openingStarted == b.openingStarted &&
                    error(a.openingGain, b.openingGain) == 0,
                "%s %d timer %d/%d gain %g/%g", route, tick, int(a.openingTimer), int(b.openingTimer),
                double(a.openingGain), double(b.openingGain));
    hybridCheck("sail-motion-impulse",
                a.oscillationTimer == b.oscillationTimer && error(a.oscillationGain, b.oscillationGain) == 0 &&
                    error(a.oscillationSign, b.oscillationSign) == 0,
                "%s %d timer %d/%d gain %g/%g sign %g/%g", route, tick, int(a.oscillationTimer),
                int(b.oscillationTimer), double(a.oscillationGain), double(b.oscillationGain),
                double(a.oscillationSign), double(b.oscillationSign));
}

// Both paths evaluate the same deformation in binary32 at the requested
// time. Compare physical values without a drift allowance.
static void compareMesh(const char* group, daGrid_c& b) {
    auto& a = live;
    double pos = 0, normal = 0;
    for (int i = 0; i < 85 * 3; ++i) {
        pos = std::max(pos, error(grid_t60::floats(&a)[i], grid_t60::floats(&b)[i]));
        normal = std::max({normal, error(grid_t60::nfloats(&a)[i], grid_t60::nfloats(&b)[i]),
                           error(grid_t60::bfloats(&a)[i], grid_t60::bfloats(&b)[i])});
    }
    hybridCheck(group, pos == 0 && normal == 0, "%s %d position %g normal %g", route, tick, pos, normal);
    maxPosition = std::max(maxPosition, pos);
    maxNormal = std::max(maxNormal, normal);
}

static void checkNormals() {
    double worst = 0;
    for (int i = 0; i < 85; ++i) {
        auto& p = live.mPacket.mPos[i];
        if (!std::isfinite(float(p.x)) || !std::isfinite(float(p.y)) || !std::isfinite(float(p.z)))
            worst = INFINITY;
        auto& n = live.mPacket.mNrm[i];
        auto& b = live.mPacket.mBackNrm[i];
        double length = std::hypot(double(n.x), double(n.y), double(n.z));
        worst = std::max(worst, error(length, 1));
        if (b.x != -n.x || b.y != -n.y || b.z != -n.z)
            worst = INFINITY;
    }
    // Binary32 sum of squares, sqrt and division, two ulps at unit scale.
    hybridCheck("sail-motion-normals", worst <= 0x1p-22, "%s %d length or opposite face error %g", route, tick,
                worst);
    maxLength = std::max(maxLength, worst);
}

// In a fully open sail with zero relative wind angle and unit gain,
// vertex zero traces an ellipse. Pin its two neighbors so the triangle
// also gives an independent shading direction. No per-vertex rotation at (0,0).
static void checkCorner(u32 phase) {
    const double theta = (phase & 0xfff8) * rad; // table discards the low three bits
    const double x = 8 * .084 * std::sin(theta), z = 8 * .042 * std::cos(theta);
    const double y = .05 * std::hypot(x, z);
    const auto& p = live.mPacket.mPos[0];
    const auto& n = live.mPacket.mNrm[0];
    const double pos = std::max({error(p.x, x), error(p.y, y), error(p.z, z - 13.75)});
    // Edges to (0,0,32) and (0,32,0) in coordinates relative to the base.
    const double nx = y + z - 32, length = std::hypot(nx, x, x);
    const double normal = std::max({error(n.x, nx / length), error(n.y, -x / length), error(n.z, -x / length)});
    // One binary32 ulp at z near -14 and two at unit scale after normalization.
    hybridCheck("sail-motion-corner", pos <= 0x1p-20 && normal <= 0x1p-22,
                "%s %d position error %g normal error %g", route, tick, pos, normal);
    maxCorner = std::max(maxCorner, pos);
    maxCornerNormal = std::max(maxCornerNormal, normal);
}

enum class Geometry { general, corner, crosswind };

// Powers are multiples of 1/32. The original angular speed is
// 2500 + 7200*power per tick, capped at 10000. Keep the odd remainder.
static int speed(Input in) { return std::min(10000, 2500 + int(7200 * in.power)); }

// Probe the stock response to the *first* sample from the same initial state.
// Its bounded displacement determines the half-step, even with different
// closing inputs. No probe state is carried to the next tick.
static void interval(Input first, Input last, Geometry geometry = Geometry::general, unsigned hybrid = 1,
                     int n = 2) {
    ++tick;
    st32(0x101ff558, ++wwhd_t60_frame);
    memcpy(ppc_ptr(scratch), ppc_ptr(stock), sizeof probe);
    const int advance = speed(first);
    if (geometry == Geometry::crosswind) {
        // At equilibrium with zero furl, twist drops out and the only
        // moving input is the wave. Start the stock solver half a tick
        // earlier (round the backward shift up for odd advances). Its
        // amplitude then trails the midpoint ripple by one full advance.
        probe.wavePhase = u32(probe.wavePhase) - (advance + 1) / 2;
    }
    execute(probe, first, 0, 1, 1);
    // The ship writes a timer once. Stock receives that write at its only
    // turn, while Hybrid receives it on the specified step and must retain it.
    Input full = last;
    full.impulse = first.impulse || last.impulse;
    execute(original, full, 0, 1, 1);
    const u32 phase = live.wavePhase;
    const int twist = live.twistAngle, angle = live.relativeWindAngle, alpha = live.mPacket.mAlpha;
    const int timer = live.openingTimer, kick = first.impulse ? 15 : int(live.oscillationTimer);
    const double opening = live.openingGain, impulse = live.oscillationGain;
    const bool started = live.openingStarted != 0;
    for (int k = 1; k < n; ++k) {
        execute(live, first, hybrid, n, k);
        if (!hybrid) {
            hybridCheck("sail-motion-legacy",
                        phase == live.wavePhase && alpha == live.mPacket.mAlpha && timer == live.openingTimer,
                        "%s %d step %d/%d", route, tick, k, n);
            continue;
        }
        int fade = alpha + (int(probe.mPacket.mAlpha) - alpha) / 2;
        hybridCheck("sail-motion-fade", fade == live.mPacket.mAlpha, "%s %d mid alpha %d/%d", route, tick,
                    int(live.mPacket.mAlpha), fade);
        if (first.scale < .06f || grid_hio().freeze) {
            hybridCheck("sail-motion-hold",
                        live.wavePhase == phase && live.twistAngle == twist && live.relativeWindAngle == angle &&
                            live.openingTimer == timer && live.openingGain == opening &&
                            live.oscillationGain == impulse && live.oscillationTimer == kick &&
                            live.openingStarted == (first.scale >= .06f && started) &&
                            !memcmp(live.mPacket.mPos, probe.mPacket.mPos, 3 * sizeof live.mPacket.mPos),
                        "%s %d hidden or frozen midpoint advanced", route, tick);
            continue;
        }
        if (geometry == Geometry::corner)
            checkCorner(phase + advance / 2);
        if (geometry == Geometry::crosswind)
            compareMesh("sail-motion-modulation", probe);
        const int turn = s16(int(probe.twistAngle) - twist), chase = s16(int(probe.relativeWindAngle) - angle);
        hybridCheck("sail-motion-half",
                    u32(live.wavePhase) - phase == advance / 2 && s16(int(live.twistAngle) - twist) == turn / 2 &&
                        s16(int(live.relativeWindAngle) - angle) == chase / 2 && !live.mIsForceWindRelAngle,
                    "%s %d phase +%u/%d twist %+d/%d wind %+d/%d", route, tick, u32(live.wavePhase) - phase,
                    advance / 2, s16(int(live.twistAngle) - twist), turn / 2,
                    s16(int(live.relativeWindAngle) - angle), chase / 2);
        double gain = std::max(error(live.openingGain, (opening + probe.openingGain) / 2),
                               error(live.oscillationGain, (impulse + probe.oscillationGain) / 2));
        // Binary64 mean versus binary32 subtraction and addition below 2.
        maxGain = std::max(maxGain, gain);
        hybridCheck("sail-motion-half-gains",
                    gain <= 0x1p-23 && live.openingStarted == 1 && live.openingTimer == (started ? timer : 15) &&
                        live.oscillationTimer == kick,
                    "%s %d gain error %g opening %d impulse %d", route, tick, gain, int(live.openingTimer),
                    int(live.oscillationTimer));
        checkNormals();
    }
    execute(live, last, hybrid, n, n);
    if (geometry == Geometry::corner)
        checkCorner(phase + speed(last));
    compareState();
    compareMesh("sail-motion-mesh", original);
    if (last.scale >= .06f && !grid_hio().freeze)
        checkNormals();
}

static Input changing(int i) {
    Input in;
    in.power = (i * 13 % 41) / 32.f;
    in.furl = (i * 7 % 17) / 16.f;
    in.yaw = 32000 + 1733 * i;
    in.sail = 947 * i - 4000;
    in.wind = -2701 * i;
    in.distance = (i % 9) * 125;
    in.event = (i % 11 == 0);
    in.forced = (i % 13 == 0);
    return in;
}

int main() {
    setup();
    reset("stable");
    for (int i : {1, 7})
        original.weights[i] = live.weights[i] = 0;
    for (int i = 0; i < 64; ++i)
        interval({}, {}, Geometry::corner);
    for (int i = 0; i < 32; ++i)
        interval({.power = (i + 1) / 32.f}, {.power = (40 - i) / 32.f}, Geometry::corner);
    reset("crosswind");
    // 0.6 * 10240 holds the relative-wind chase still at a nonzero angle.
    live.relativeWindAngle = original.relativeWindAngle = 6144;
    for (int i = 0; i <= 40; ++i) {
        Input in{.power = i / 32.f, .yaw = 0x8000 + 10240};
        interval(in, in, Geometry::crosswind);
    }
    reset("changing");
    for (int i = 0; i < 96; ++i)
        interval(changing(i), changing(i));
    reset("turn within pair");
    for (int i = 0; i < 64; ++i)
        interval(changing(2 * i), changing(2 * i + 1));

    for (bool swift : {false, true}) {
        for (bool late : {false, true}) {
            reset(swift ? (late ? "swift late" : "swift early") : (late ? "ordinary late" : "ordinary early"),
                  false);
            Input in;
            in.swift = swift;
            in.yaw += swift ? -8192 : 8192;
            in.distance = 0;
            for (int i = 1; i <= 32; ++i) {
                Input first = in, last = in;
                if (i == 1)
                    (late ? last : first).impulse = true;
                interval(first, last);
                const int remaining = i >= (swift ? 15 : 11) ? 0 : 15 - i;
                hybridCheck("sail-motion-duration",
                            live.oscillationTimer == remaining && live.openingTimer == std::max(0, 16 - i) &&
                                live.mPacket.mAlpha == std::max(50, 120 - 5 * i) &&
                                (swift ? live.oscillationSign < 0 : live.oscillationSign > 0),
                            "%s %d opening %d kick %d alpha %d", route, i, int(live.openingTimer),
                            int(live.oscillationTimer), int(live.mPacket.mAlpha));
            }
        }
    }
    reset("furl and reopen", false);
    for (float scale : {1.f, .5f, .06f, .059f, 0.f, .06f, .2f, 1.f}) {
        Input in;
        in.scale = scale;
        in.furl = 1.f - scale;
        interval(in, in);
        hybridCheck("sail-motion-reset",
                    live.openingStarted == (scale >= .06f) && (tick != 6 || live.openingTimer == 15),
                    "tick %d timer %d", tick, int(live.openingTimer));
    }
    grid_hio().freeze = 1;
    interval({}, {});
    grid_hio().freeze = 0;
    interval({}, {});
    // Neither a new process at the same address nor a nonconsecutive
    // closing step may consume the previous interval's starting scalars.
    for (bool replace : {false, true}) {
        reset(replace ? "replacement" : "gap");
        execute(live, changing(7), 1, 2, 1);
        if (replace) {
            reset("replacement", false);
            original.wavePhase = live.wavePhase = 0x12345u;
            original.mPacket.mAlpha = live.mPacket.mAlpha = 220;
        } else {
            liveStep += 2;
            memcpy(ppc_ptr(stock), ppc_ptr(paired), sizeof original);
        }
        execute(original, changing(17), 0, 1, 1);
        execute(live, changing(17), 1, 2, 2);
        compareState();
        compareMesh("sail-motion-interrupt", original);
        interval(changing(9), changing(10));
    }
    for (int n : {1, 2, 4}) {
        reset(n == 1 ? "unpaired" : "legacy", false);
        for (int i = 0; i < 6; ++i)
            interval(changing(i), changing(i), Geometry::general, n == 1, n);
    }
    printf("Sail motion max error position %.9g normal %.9g length %.9g midpoint gain %.9g\n", maxPosition,
           maxNormal, maxLength, maxGain);
    printf("Sail corner max error position %.9g normal %.9g\n", maxCorner, maxCornerNormal);
    return hybridResults();
}
