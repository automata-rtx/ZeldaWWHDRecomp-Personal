// SPDX-License-Identifier: MPL-2.0
// Offline mouse -> controller checks, before the game's deadzone and angle carry.
#include <cassert>
#include <cstdio>
#include "fork/hybrid.h"
#include "mods/camera_mouse.h"

namespace hy = fork::hybrid;
namespace mouse = mods::camera_mouse;

struct Stick { float x = 0, y = 0; };
struct Mouse {
    mouse::Cannon cannon;
    float dx = 0, dy = 0;
    Stick read(uint64_t frame, bool fresh, float sensitivity = .15f,
               bool ix = false, bool iy = false, Stick pad = {}) {
        const auto s = hy::inputSample(frame);
        assert(cannon.apply(s.key, s.half, dx, dy, sensitivity, ix, iy, pad.x, pad.y) == fresh);
        return pad;
    }
};

static void sensitivity() {
    for (float k : {.08f, .15f, .45f, 1.f})
        for (float points : {-33.f, -12.5f, -3.f, 0.f, .25f, 7.f, 12.5f, 33.f})
            for (bool flip : {false, true}) {
                // Same velocity for one full read and two half reads.
                // Binary halving/doubling is exact over this input range.
                Mouse m;
                hy::beginInput(10, false);
                m.dx = points;
                m.dy = -points * .5f;
                const auto full = m.read(0, true, k, flip, !flip);
                const float scale = k / .15f;
                assert(full.x == mouse::fallback_stick(points * scale) * (flip ? -1 : 1));
                assert(full.y == mouse::fallback_stick(points * .5f * scale) * (flip ? 1 : -1));
                for (int phase : {0, 1}) {
                    hy::beginInput(11 + phase, true);
                    m.dx = points * .5f;
                    m.dy = -points * .25f;
                    const auto half = m.read(1, true, k, flip, !flip);
                    assert(half.x == full.x && half.y == full.y);
                    assert(!m.dx && !m.dy);
                }
            }
    // Negative controls: unscaled half input loses sensitivity, scaling
    // after the clamp would exceed the maximum stick deflection.
    assert(mouse::fallback_stick(3) != mouse::fallback_stick(6));
    assert(2 * mouse::fallback_stick(15) > 1);
}

static void cadence(int start) {
    Mouse m;
    uint64_t frame = 10;
    hy::beginInput(100 + start, true);
    m.dx = 4;
    auto a = m.read(frame, true);
    assert(a.x == .64f && !a.y);
    // Mouse movement after VPAD belongs to the next read, including on
    // the closing step where the original frame counter changes.
    m.dx = -2;
    m.dy = 8;
    assert(m.read(frame, false).x == a.x);
    if (start) ++frame;
    for (int i = 0; i < 4; ++i) {
        auto again = m.read(frame, false);
        assert(again.x == a.x && !again.y && m.dx == -2 && m.dy == 8);
    }
    hy::beginInput(101 + start, true);
    auto b = m.read(frame, true);
    assert(b.x == -.32f && b.y == -1);
    hy::beginInput(102 + start, true);
    auto c = m.read(frame + 1, true);
    assert(!c.x && !c.y);
    // At the threshold either physical axis wins, consuming both deltas.
    for (Stick pad : {Stick{.2f, 0}, Stick{0, -.7f}}) {
        hy::beginInput(103 + start, true);
        m.dx = m.dy = 8;
        auto p = m.read(frame, true, .15f, false, false, pad);
        assert(p.x == pad.x && p.y == pad.y && !m.dx && !m.dy);
        hy::beginInput(104 + start, true);
        auto released = m.read(frame, true);
        assert(!released.x && !released.y);
        start += 2;
    }
    // Leave cannon mode / lose mouse capture, then re-enter.
    m.cannon = {};
    assert(!m.read(frame, true).x);
}

int main() {
    Mouse m;
    m.dx = 4;
    auto original = m.read(8, true);
    assert(original.x == .32f && m.read(8, false).x == .32f);
    hy::request(true);
    assert(hy::latch());
    sensitivity();
    cadence(0);
    cadence(1);
    hy::beginInput(8, true);
    m.dx = 4;
    assert(m.read(8, true).x == .64f);
    hy::disable();
    assert(hy::latch());
    assert(!m.read(8, true).x);
    puts("Hybrid cannon: constant velocity, reversal, saturation, priority, release and fallback OK");
}
