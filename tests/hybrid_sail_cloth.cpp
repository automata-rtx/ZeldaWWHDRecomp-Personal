// Offline daGrid_c::_draw -> 021625DC -> daHo_packet_c::updateMaterial.
// Use synthetic geometry, material storage and GX2 services.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <algorithm>
#include <array>
#include <cmath>
#include "d/actor/d_a_grid.h"
#include "d/actor/d_a_grid_t60.h"
#include "fork/hybrid.h"
#include "fork/hybrid_camera.h"
#include "interp_keep.h"
#include "interp_pacing.h"
#include "t60/t60_draw.h"
#include "hybrid_checks.h"
#include <windows.h>

static constexpr u32 actor = 0x11000000, packet = actor + 0x3bc, matrix = actor + 0x3000;
static constexpr u32 play = actor + 0x10000, buffers = actor + 0x20000;
static double stepTime;
static unsigned pass, uploads, keeps, flushed;
static bool enabledFX = true, executing, hybridOwner = true;
static Cpu cpuState;
extern "C" {
void hook_021625DC(Cpu*);
void ppc_trap(Cpu*, u32) { std::abort(); }
void gmem_stack_fresh(u32 ea, u32 n, u32) { memset(ppc_ptr(ea), 0, n); }
float wwhd_t60_dt = 1.f;
unsigned wwhd_fork_hybrid() {
    return !hybridOwner ? 0u : fork::hybrid::step() ? 1u : 2u;
}
u32 wwhd_t60_tick30, wwhd_t60_steps = 2, wwhd_t60_first, wwhd_t60_step_counter, wwhd_t60_frame;
int wwhd_t60_test_convert, wwhd_t60_test_unconvert;
T60Pad wwhd_t60_pad;
int wwhd_t60_proc_converted(int p) { return t60_converted(p); }
int wwhd_t60_test_converted(int) { return 0; }
int wwhd_t60_test_unconverted(int) { return 0; }
int t60_parse_convert_list(const char*, int*, int) { return 0; }
int wwhd_t60_held(u32) { return 0; }
void wwhd_t60_hold30_request(u32) { std::abort(); }
int wwhd_t60_latch_pending(u32, u32) { return 0; }
}
namespace mods {
bool camera_turned_by_player() { return false; }
bool manual_camera_without_gesture() { return false; }
} // namespace mods
namespace fork::hybrid_camera {
std::optional<Sample> live(const Observation&) { return {}; }
} // namespace fork::hybrid_camera
namespace t60 {
bool active() { return wwhd_t60_steps > 1; }
u64 steps_run() { return wwhd_t60_step_counter; }
int selected_n() { return 2; }
double step_time() { return stepTime; }
bool sub_step() { return fork::hybrid::step() && !tick30(); }
namespace world {
bool all_converted() { return false; }
} // namespace world
} // namespace t60
void log_msg(const char*, ...) {}
namespace interp {
using pacing::lerp_f;
static bool g_hold, g_step40, g_exact_step, g_record_logic;
static float g_t40;
static int g_phase, g_step_n;
static u64 g_logic_steps, g_record_passes;
static struct {
    bool initialized = true;
} hybridClock;
bool hybrid_on() { return fork::hybrid::active(); }
bool enabled() { return enabledFX; }
bool in_execute() { return executing; }
#include "interp.inc"
bool blend_draw() { return enabled() && !record_pass(); }
u64 hold_pass_count() { return g_record_passes; }
void blend_world_matrix(const float* a, const float* b, float* out, float t) { blend_mtx(a, b, out, t); }
static DrawSideWords sideWords;
void keep_draw_side(u32 ea) {
    if (ea != packet + 0x1638)
        std::abort();
    sideWords.add(ea);
    ++keeps;
}
} // namespace interp

static u8 grid_vertexIndices[172 * 3];
#include "grid.inc"

void* grid_getPlay() { return ppc_ptr(play); }
void grid_MtxTrans(float x, float y, float z, int) {
    for (int k = 0; k < 12; ++k)
        stf32(matrix + 4 * k, k % 5 == 0 ? 1.f : 0.f);
    stf32(matrix + 12, x);
    stf32(matrix + 28, y);
    stf32(matrix + 44, z);
}
void grid_mDoMtx_XrotM(void*, short) {}
void grid_mDoMtx_YrotM(void*, short) {}
void grid_mDoMtx_ZrotM(void*, short) {}
void grid_MtxScale(float, float, float, int) {}
void grid_PSMTXCopy(void* src, void* dst) { memcpy(dst, src, 48); }
void grid_PSMTXCopy_2(be<u32>* src, void* dst) { memcpy(dst, src, 48); }
void grid_J3DDrawBuffer__entryImm(void*, void*, int) {}
void grid_lockTextureManager(void*) { std::abort(); }
void* grid_getObjectResource(void*, be<u32>*, int) { std::abort(); }
void grid_loadTextureResource(void*, void*) { std::abort(); }
void grid_assignTexture(void*, void*) { std::abort(); }
void grid_unlockTextureManager(void*) { std::abort(); }
void grid_updateLighting(void*) {}
void grid_copyViewMatrix(be<u32>*, void*) {}
void grid_setMaterialView(void*, int, be<u32>*, void*, void*) {}
void grid_signedColorToFloat(be<u32>*, void*) {}
void grid_scaleMaterialColor(void*, be<u32>*, float) {}
void grid_scaleUniformColor(void*, float) {}
void grid_byteColorToFloat(void*, void*) {}
void grid_updateMaterialUniforms(void*, int) {}
void grid_flushVertexBuffer(void* v, int offset, unsigned length) {
    const u32 index = ld32(packet + 0x1638) + 2 * flushed;
    if (gabi::ea(v) != packet + 0xce8 + 0x254 * index + 4 || offset || length != 172 * sizeof(GridVertex))
        std::abort();
    ++flushed;
}
extern "C" void f_021625DC_orig(Cpu* c) {
    ++uploads;
    gabi::at<daHo_packet_c>(c->r[3])->updateMaterial();
}
void grid_updateSailMaterial(void* p) {
    cpuState.r[3] = gabi::ea(p);
    hook_021625DC(&cpuState);
}

static auto* grid = gabi::at<daGrid_c>(actor);
static auto& sail = grid->mPacket;
static double maxPosition, maxNormal;

// Supply the packet a solver would publish on each physical step. The
// midpoint bows out of the endpoint chord and uses the third normal axis.
void clothPose(int frame, bool mid = false) {
    for (int j = 0; j < 85; ++j) {
        for (int k = 0; k < 3; ++k) {
            int i = j * 3 + k;
            const int bend = j == 84 ? (mid ? 4 : 8 * (frame % 2)) : 0;
            const int bow = mid ? 2 * (1 + j % 3) : 0;
            grid_t60::floats(grid)[i] = j + (4 * frame + 2 * mid) * (k + 1) + bend + bow;
            const float normal = float((frame + j + 2 * mid) % 3 == k);
            grid_t60::nfloats(grid)[i] = normal;
            grid_t60::bfloats(grid)[i] = -normal;
        }
    }
}

void display(int frame, int slot) {
    using namespace interp;
    // As in pass_begin, slot zero can still close the previous mode's pair.
    if (slot || wwhd_t60_steps == 1)
        hybridOwner = fork::hybrid::active();
    g_logic_steps = frame;
    g_hold = slot > 0;
    g_phase = slot;
    g_step_n = fork::hybrid::window.count - 1;
    if (record_pass())
        ++g_record_passes;
    t60::draw::pass_start(++pass);
}

void draw(bool visible = true) {
    const auto previous = t60::draw::draw_begin(actor);
    const u32 before = sail.materialPool.current;
    uploads = keeps = flushed = 0;
    interp::sideWords.clear();
    std::array<u32, 85 * 9> live;
    memcpy(live.data(), sail.mPos, sizeof live);
    grid->scale.y = visible ? 1.f : .05f;
    if (!grid->_draw())
        std::abort();
    t60::draw::draw_end(previous);
    hybridCheck("sail-gpu",
                uploads == visible && keeps == (visible && enabledFX) && flushed == 2u * visible &&
                    sail.materialPool.current == (before ^ visible),
                "pass %u uploads %u keeps %u flushes %u", pass, uploads, keeps, flushed);
    hybridCheck("sail-restore",
                !memcmp(live.data(), sail.mPos, sizeof live) && (!visible || !memcmp(ppc_ptr(matrix), &sail.mMtx, 48)),
                "pass %u", pass);
    if (interp::record_blended())
        ++interp::g_record_passes;
}

void timeline(int cap) {
    fork::hybrid::current = cap;
    st32(actor + 4, cap);
    clothPose(0);
    int remainder = 0, sample = 0;
    auto& win = fork::hybrid::window;
    for (int frame = 1; frame <= 12; ++frame) {
        win.plan(cap, remainder);
        for (int slot = 0; slot < win.count; ++slot) {
            const bool close = slot == 0, mid = slot == win.middle;
            fork::hybrid::gamePass = close || mid;
            display(frame, slot);
            if (close || mid) {
                stepTime = frame + (mid ? .5 : 0);
                wwhd_t60_first = mid;
                wwhd_t60_tick30 = close;
                ++wwhd_t60_step_counter;
                st32(0x101ff558, frame + mid);
                const float previous = t60_set_dt(.5f);
                const bool picture = grid_t60::begin(grid);
                hybridCheck("sail-step", !picture && t60::dt() == .5f,
                            "cap %d step %g picture %d dt %g", cap, stepTime, picture, t60::dt());
                clothPose(frame, mid);
                grid_t60::end(grid, true);
                t60_set_dt(previous);
                grid->current.pos.x = 16 * stepTime;
                grid->current.pos.y = mid ? 12.f : 0.f;
                t60::draw::note_execute(actor);
            }
            const u32 buffer = sail.materialPool.current;
            std::array<u32, sizeof(daGrid_c) / 4> saved;
            if (!fork::hybrid::step())
                memcpy(saved.data(), grid, sizeof saved);
            draw();
            // Reference from display deadlines, independent of pass_t and
            // the history picker. At creation no prior pose exists.
            const double t = std::max(1., 30. * ++sample / cap);
            const double f = t - std::floor(t);
            // Barycentric weights for start, physical midpoint and end.
            const double start = std::max(0., 1 - 2 * f), end = std::max(0., 2 * f - 1);
            const double half = 1 - start - end;
            const double length = std::hypot(start + end, half);
            double pos = 0, nrm = 0;
            auto measure = [](double& worst, double v, double expected) {
                worst = std::isfinite(v) ? std::max(worst, std::abs(v - expected)) : INFINITY;
            };
            for (int side = 0; side < 2; ++side) {
                auto* verts = (GridVertex*)sail.materialPool.materials[buffer + 2 * side].vertices.get();
                for (int i = 0; i < 172; ++i) {
                    for (int k = 0; k < 3; ++k) {
                        const int axis = (int(t) + grid_vertexIndices[3 * i + 1]) % 3;
                        const double expected = (axis == k ? start : (axis + 1) % 3 == k ? end : half) / length;
                        const int vertex = i % 85;
                        const double bend = vertex == 84 ? 8 * (int(t) % 2 ? 1 - f : f) : 0;
                        const double bow = 2 * (1 + vertex % 3) * half;
                        measure(pos, ldf32(gabi::ea(&verts[i].position) + 4 * k), vertex + 4 * (k + 1) * t + bend + bow);
                        measure(nrm, ldf32(gabi::ea(&verts[i].normal) + 4 * k), side ? -expected : expected);
                    }
                }
            }
            // At most two binary32 ulps at the largest coordinate (<256)
            // and four at unit scale after the dot, sqrt and division.
            double x = sail.modelMatrix.m[0][3];
            double y = sail.modelMatrix.m[1][3];
            hybridCheck("sail-midpoint", std::abs(y - 24 * std::min(f, 1 - f)) <= 0x1p-19,
                        "cap %d pass %u got %g expected %g", cap, pass, y, 24 * std::min(f, 1 - f));
            hybridCheck("sail-placement", std::abs(x - 16 * t) <= 0x1p-15, "cap %d pass %u got %g expected %g", cap,
                        pass, x, 16 * t);
            hybridCheck("sail-positions", pos <= 0x1p-15, "cap %d pass %u error %g", cap, pass, pos);
            hybridCheck("sail-normals", nrm <= 0x1p-21, "cap %d pass %u error %g", cap, pass, nrm);
            maxPosition = std::max(maxPosition, pos);
            maxNormal = std::max(maxNormal, nrm);
            if (!fork::hybrid::step()) {
                std::vector<u32> keep;
                interp::sideWords.indices_in(actor, saved.size(), keep);
                interp::put_back_words((u32*)grid, saved.data(), saved.size(), 0, keep);
                hybridCheck("sail-put-back", sail.materialPool.current == (buffer ^ 1),
                            "cap %d pass %u reused buffer %u", cap, pass, buffer);
            }
        }
    }
    hybridCheck("sail-cadence", sample == 12 * cap / 30, "cap %d drew %d", cap, sample);
}

// One record followed by quarter, half and three-quarter draws. Without
// alignment, the ordinary packet hook must still interpolate once.
void pose(int frame, int slot, int value, bool visible = true) {
    display(frame, slot);
    wwhd_t60_tick30 = slot == 0;
    stepTime = frame;
    t60::draw::note_execute(actor);
    grid->current.pos.x = 16 * value;
    clothPose(value);
    draw(visible);
}

void expect(const char* name, double value) {
    u32 last = u32(sail.materialPool.current) ^ 1;
    const double x = sail.modelMatrix.m[0][3];
    auto* verts = (GridVertex*)sail.materialPool.materials[last].vertices.get();
    const double v = verts[0].position.x;
    hybridCheck(name, x == 16 * value && v == 4 * value, "pass %u matrix %g vertex %g expected %g %g", pass, x, v,
                16 * value, 4 * value);
}

// Only the last position component crosses the cut. Check the first
// uploaded vertex, including its independently indexed normals on both faces.
void cutBoundary() {
    for (int jump : {400, 401}) {
        st32(actor + 4, 3000 + jump);
        pose(1, 3, 1);
        const float last = grid_t60::floats(grid)[254];
        display(2, 0);
        stepTime = 1.5;
        t60::draw::note_execute(actor);
        grid->current.pos.x = 32;
        clothPose(1, true);
        grid_t60::floats(grid)[254] = last + jump;
        // Vertex 1 reads normal 10. Reverse its direction exactly.
        for (int k = 0; k < 3; ++k) {
            grid_t60::nfloats(grid)[30 + k] = -float(k == 2);
            grid_t60::bfloats(grid)[30 + k] = float(k == 2);
        }
        draw();
        const bool cut = jump > 400;
        for (int side = 0; side < 2; ++side) {
            const u32 index = (u32(sail.materialPool.current) ^ 1) + 2 * side;
            auto* v = (GridVertex*)sail.materialPool.materials[index].vertices.get();
            const float sign = side ? -1.f : 1.f;
            hybridCheck("sail-cut-boundary", sail.modelMatrix.m[0][3] == 24 && v[0].position.x == (cut ? 8 : 6) &&
                            std::abs(v[0].normal.x - sign * (cut ? 1. : std::sqrt(.5))) <= 0x1p-21,
                        "jump %d side %d position %g normal %g", jump, side, double(v[0].position.x), double(v[0].normal.x));
            hybridCheck("sail-opposed", v[1].normal.z == -sign, "jump %d side %d normal %g", jump, side, double(v[1].normal.z));
        }
    }
    st32(actor + 4, 3500);
    pose(1, 3, 1);
    pose(2, 0, 30);
    hybridCheck("sail-placement-cut", sail.modelMatrix.m[0][3] == 480, "matrix %g", double(sail.modelMatrix.m[0][3]));
}

// Same actor and consecutive draws throughout. F1 changes the display
// first. The next hold pass changes the owner, even without an execute.
void switchModes() {
    st32(actor + 4, 4000);
    wwhd_t60_steps = 2;
    fork::hybrid::current = 0;
    hybridOwner = false;
    pose(1, 0, 1);
    display(1, 2);
    stepTime = 1.5;
    t60::draw::note_execute(actor);
    grid->current.pos.x = 24;
    clothPose(12); // legacy extrapolation must be ignored at the close
    draw();
    fork::hybrid::gamePass = false;
    display(1, 3);
    draw();
    fork::hybrid::gamePass = true;
    fork::hybrid::current = 120;
    pose(2, 0, 2);
    expect("sail-legacy-close", 1.0625);
    fork::hybrid::gamePass = false;
    display(2, 1);
    draw();
    expect("sail-pair-entry", 2);

    fork::hybrid::gamePass = true;
    display(2, 2);
    stepTime = 2.5;
    t60::draw::note_execute(actor);
    grid->current.pos.x = 40;
    clothPose(2, true);
    draw();
    fork::hybrid::gamePass = false;
    display(2, 3);
    draw();
    fork::hybrid::current = 0;
    fork::hybrid::gamePass = true;
    pose(3, 0, 3);
    // W = 2.25, halfway from x=8 to the real midpoint x=12.
    const u32 index = u32(sail.materialPool.current) ^ 1;
    auto* v = (GridVertex*)sail.materialPool.materials[index].vertices.get();
    hybridCheck("sail-pair-close", sail.modelMatrix.m[0][3] == 36 && v[0].position.x == 10,
                "matrix %g vertex %g", double(sail.modelMatrix.m[0][3]), double(v[0].position.x));
    fork::hybrid::gamePass = false;
    display(3, 1);
    draw();
    expect("sail-legacy-entry", 3);
    fork::hybrid::gamePass = true;
}

void controls(bool disabled) {
    int remainder = 0;
    fork::hybrid::window.plan(120, remainder);
    fork::hybrid::current = 120;
    fork::hybrid::gamePass = true;
    st32(actor + 4, 1000);
    grid->current.pos.y = 0;
    if (disabled) {
        pose(1, 3, 1);
        for (int i = 0; i < 3; ++i) {
            pose(2, i, 2);
            expect("sail-words-disabled", 1 + .25 * (i + 1));
        }
        return;
    }
    wwhd_t60_steps = 1; // Hybrid without a pair, even on a converted actor
    pose(1, 3, 1);
    pose(2, 0, 2);
    expect("sail-single-step", 1.25);
    executing = true;
    pose(2, 1, 2);
    expect("sail-execute", 2);
    executing = false;
    enabledFX = false;
    pose(2, 2, 2);
    expect("sail-disabled", 2);
    enabledFX = true;

    pose(2, 3, 2);

    // A replacement can draw before its first execute. No valid history
    // exists yet. Do not borrow a packet saved by its previous occupant.
    wwhd_t60_steps = 2;
    st32(actor + 4, 2001);
    display(3, 0);
    grid->current.pos.x = 16 * 8;
    clothPose(8);
    draw();
    expect("sail-before-execute", 8);
    wwhd_t60_steps = 1;
    pose(3, 3, 2);
    st32(actor + 4, 2002);

    // A fresh words run selects the live values (no memory swap).
    // It must ignore the fallback record and invalidate it on exit.
    wwhd_t60_steps = 2;
    pose(4, 0, 3);
    expect("sail-entry", 3);
    wwhd_t60_steps = 1;
    pose(4, 1, 4);
    expect("sail-exit", 4);
    pose(4, 3, 4);
    wwhd_t60_steps = 2;
    st16(actor + 0xe, 0);
    pose(5, 0, 5);
    expect("sail-unconverted", 4.25);
    pose(5, 1, 40); // placement cut
    expect("sail-unconverted", 40);
    st16(actor + 0xe, 0xab);
    pose(5, 3, 5);
    pose(6, 0, 6, false); // furled sail submits no packet
    pose(6, 1, 7);
    expect("sail-unfurl", 7);
    st32(actor + 4, 1001);
    pose(6, 2, 8);
    expect("sail-reuse", 8);
    pose(6, 3, 8);
    // The word history snaps the entire vertex/normal block on a cut,
    // while the matrix continues along its own short path.
    display(7, 0);
    stepTime = 7;
    t60::draw::note_execute(actor);
    grid->current.pos.x = 16 * 9;
    clothPose(50);
    draw();
    auto* verts = (GridVertex*)sail.materialPool.materials[u32(sail.materialPool.current) ^ 1].vertices.get();
    hybridCheck("sail-cut", sail.modelMatrix.m[0][3] == 132 && verts[0].position.x == 200 && verts[0].normal.z == 1,
                "cut matrix %g position %g normal %g", double(sail.modelMatrix.m[0][3]), double(verts[0].position.x),
                double(verts[0].normal.z));

    // Direct material upload outside daGrid_c::_draw. Even a converted
    // process drawing a different packet cannot claim these words.
    const u32 other = actor + 0x7000;
    st16(other + 0xe, 0xab);
    for (int i = 0; i < 2; ++i) {
        display(7 + i, i ? 0 : 3);
        const u32 previous = t60::draw::draw_begin(other);
        sail.mMtx.m[0][3] = 16 * (1 + i);
        clothPose(1 + i);
        flushed = 0;
        grid_updateSailMaterial(&sail);
        t60::draw::draw_end(previous);
        expect("sail-other-owner", 1 + i * .25);
    }

    cutBoundary();
    // Same process after a single-step record. Neither the earlier paired
    // history nor the fallback packet should influence the new pair.
    wwhd_t60_steps = 1;
    pose(2, 3, 3);
    wwhd_t60_steps = 2;
    pose(3, 0, 5);
    expect("sail-reentry", 5);
    switchModes();

    // Negative control: legacy True keeps both historic stages.
    // At a quarter pass the old hook takes a quarter of a quarter.
    fork::hybrid::current = 0;
    for (int n : {2, 4}) {
        wwhd_t60_steps = n;
        st32(actor + 4, 2000 + n);
        pose(1, 3, 1);
        pose(2, 0, 2);
        expect("sail-legacy", 1.0625);
    }
}

int main(int argc, char**) {
    for (u32 page : {0x10180000u, 0x101f0000u, 0x10460000u, 0x10470000u, 0x104b0000u, actor, play, buffers})
        if (!VirtualAlloc(ppc_ptr(page), 65536, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE))
            return 2;
    gabi::cpu = &cpuState;
    cpuState.r[1] = actor + 0xff00;
    grid_shipAddress() = actor + 0x4000;
    grid_matrixAddress() = matrix;
    gabi::at<GridPlayView>(play)->opaqueBuffer = actor + 0x5000;
    st16(actor + 0xe, 0xab);
    sail.textureInitialized = 1;
    sail.mAlpha = 255;
    sail.drawMaterials.v = actor + 0x6000;
    for (int i = 0; i < 4; ++i) {
        auto& m = sail.materialPool.materials[i];
        m.vertices.v = buffers + i * 0x2000;
        gabi::at<GridVertexBufferView>(gabi::ea(m.vertexBuffer))->byteLength = 172 * sizeof(GridVertex);
    }
    for (int i = 0; i < 172; ++i) {
        grid_vertexIndices[i * 3] = i % 85;
        grid_vertexIndices[i * 3 + 1] = (i * 7 + 3) % 85;
    }
    if (argc > 1) {
        controls(true);
        return hybridResults();
    }
    for (int cap : {60, 90, 100, 120, 144, 175, 240})
        timeline(cap);
    controls(false);
    printf("Sail max error position %.9g normal %.9g\n", maxPosition, maxNormal);
    return hybridResults();
}
