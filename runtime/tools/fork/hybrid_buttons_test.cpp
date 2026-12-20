// SPDX-License-Identifier: MPL-2.0
// Offline integration of the SDL queue with the real mapping, menu gate
// and controller/pass ordering. No host devices or guest code.
#include <cassert>
#include "fork/hybrid_clock.h"
#include "fork/hybrid_buttons.h"
#include "../../src/input_map.cpp"
#include "../../src/t60/t60.cpp"

void log_msg(const char*, ...) {}
namespace hy = fork::hybrid;
using input::PadState;
using input_map::menu_buttons;

static PadState mapped(const input_map::Mapping& m, int button) {
    float values[input_map::kPadCount]{};
    values[button] = 1;
    return input_map::controller_state(m, values);
}

struct Pad {
    hy::Buttons buttons;
    PadState physical;
    uint64_t ms = 120;
    void poll(PadState p = {}, bool listening = true) {
        physical = p;
        buttons.sample(ms++, physical, listening);
    }
    PadState read() {
        auto p = physical;
        buttons.take(ms++, p);
        return p;
    }
};

// Start a tap on either physical phase. Both controller APIs read before
// pass_begin. An actor can read after it, and more input can arrive then.
static void tap(const PadState& down, uint32_t play, uint32_t menu, int phase, bool playing) {
    t60::reset_pair();
    uint64_t frame = 1;
    t60::pass_begin(true, false, 0, 4, frame);
    wwhd_t60_world60 = 1;
    t60::pass_begin(true, true, 1, 4, frame);
    Pad pad;
    pad.poll();
    input_map::MenuGate gate;
    assert(gate.apply({}, playing, hy::active()) == 0);
    for (int i = 0; i < 4; ++i) {
        const bool first = !(i & 1);
        assert(t60::next_pass_step(true, first, first ? 2 : 0, 4));
        hy::beginInput(t60::steps_run() + 1, true);
        if (i == phase) {
            pad.poll(down);
            pad.poll();
            // Old buttons-only restoration with masks from the release.
            PadState wrong = pad.physical;
            wrong.buttons = down.buttons;
            assert(menu_buttons(wrong) != menu);
        }
        const auto key = hy::sampleKey(frame);
        auto check = [&] {
            auto p = pad.read();
            assert(p.buttons == (i == phase ? play : 0));
            assert(menu_buttons(p) == (i == phase ? menu : 0));
            input_map::note_device_input({}, p);
            input_map::merge_buttons(p, {});
            input_map::set_menu_context(!playing);
            assert(gate.apply(p, playing, hy::active()) == (i == phase ? (playing ? play : menu) : 0));
        };
        if (i == phase) input_map::set_menu_context(playing);
        const auto prompts = input_map::generation();
        check(); // VPAD
        if (i == phase) assert(prompts != input_map::generation());
        hy::beginInput(t60::steps_run() + 1, true);
        check(); // KPAD
        const auto before = t60::steps_run();
        if (!first) ++frame;
        t60::pass_begin(true, first, first ? 2 : 0, 4, frame);
        assert(t60::steps_run() == before + 1 && hy::sampleKey(frame) == key);
        check(); // e.g. climb's B read
        if (i == phase) {
            auto old = pad;
            hy::beginInput(t60::steps_run() + 1, true); // old key advanced at pass_begin
            const auto lost = old.read();
            assert(!lost.buttons && !menu_buttons(lost));
            hy::beginInput(t60::steps_run(), true);
        }
        wwhd_t60_world60 = 1;
        t60::pass_begin(true, true, first ? 3 : 1, 4, frame);
        assert(!hy::step());
        check();
    }
}

static void switchContext(const PadState& down, bool play) {
    input_map::MenuGate gate;
    Pad pad;
    pad.poll();
    pad.poll(down);
    hy::beginInput(1, true);
    assert(gate.apply(pad.read(), play, hy::active()) == (play ? input::kX : input::kA));
    hy::beginInput(2, true);
    assert(!gate.apply(pad.read(), !play, hy::active())); // held across play/menu
    pad.poll();
    hy::beginInput(3, true);
    assert(!gate.apply(pad.read(), !play, hy::active()));
    pad.poll(down);
    pad.poll();
    hy::beginInput(4, true);
    auto p = pad.read();
    input_map::merge_buttons(p, PadState{input::kY});
    assert(gate.apply(p, !play, hy::active()) == ((play ? input::kA : input::kX) | input::kY));
}

static void freshContext(const PadState& down, bool play) {
    input_map::MenuGate gate;
    Pad pad;
    pad.poll();
    hy::beginInput(10, true);
    assert(!gate.apply(pad.read(), !play, hy::active()));
    pad.poll(down);
    pad.poll();
    hy::beginInput(11, true);
    const auto expected = play ? down.buttons : menu_buttons(down);
    for (int read = 0; read < 3; ++read)
        assert(gate.apply(pad.read(), play, hy::active()) == expected);
    hy::beginInput(12, true);
    assert(!gate.apply(pad.read(), play, hy::active()));
}

static void capDuringRead(const PadState& down, bool pollAgain) {
    Pad pad;
    pad.poll();
    pad.poll(down);
    pad.poll();
    pad.poll(down);
    pad.poll();
    const auto check = [&] {
        const auto p = pad.read();
        assert(p.buttons == down.buttons && menu_buttons(p) == menu_buttons(down));
    };
    hy::beginInput(20, true);
    check();
    hy::request(true, hy::fps() == 120 ? 144 : 120);
    assert(hy::latch());
    if (pollAgain) pad.poll();
    check();
    check();
    for (int i : {21,22}) {
        hy::beginInput(i, true);
        const auto p = pad.read();
        assert(!p.buttons && !menu_buttons(p));
    }
}

static void cancelRead(const PadState& down) {
    for (int reason : {0,1,2,3}) {
        Pad pad;
        pad.poll();
        pad.poll(down);
        pad.poll();
        hy::beginInput(23, true);
        assert(pad.read().buttons == input::kX);
        if (reason == 0) pad.poll({}, false);
        if (reason == 1) t60::reset_pair();
        if (reason == 2) {
            hy::disable();
            assert(hy::latch());
            hy::request(true,120);
            assert(hy::latch());
        }
        if (reason == 3) pad.ms += 101;
        auto p = pad.read();
        assert(!p.buttons && !menu_buttons(p));
    }
}

static void invalidation(const PadState& down) {
    for (int reason = 0; reason < 5; ++reason) {
        Pad pad;
        pad.poll();
        pad.poll(down);
        pad.poll();
        if (reason == 0) pad.poll({}, false); // capture / focus
        if (reason == 1) t60::reset_pair();
        if (reason == 2) { pad.ms += 101; pad.poll(); } // gap in SDL polling
        if (reason == 3) pad.ms += 101;
        if (reason == 4) { hy::request(true, hy::fps() == 120 ? 144 : 120); assert(hy::latch()); }
        hy::beginInput(31, false);
        const auto p = pad.read();
        assert(!p.buttons && !menu_buttons(p));
        pad.poll();
        pad.poll(down);
        pad.poll();
        hy::beginInput(32, false);
        const auto q = pad.read();
        assert(q.buttons == input::kX && menu_buttons(q) == input::kA);
    }
}

static void controllerGate() {
    hy::Clock clock;
    uint64_t frame = 1;
    int waits = 0;
    auto wait = [&](int64_t when) {
        assert(when == clock.origin + hy::Clock::period / (waits % 2 ? 1 : 2));
        ++waits;
    };
    t60::reset_pair();
    // Unpaced steps and the first read before the clock starts.
    for (bool paced : {false, false, true}) {
        const auto next = t60::steps_run() + 1;
        assert(clock.inputStep(paced, false, 0, 1, false, wait));
        auto sample = hy::inputSample(frame);
        assert(sample.key == (hy::inputTag | next) && !sample.half && !waits);
        t60::pass_begin(paced, false, 0, 1, ++frame);
        assert(t60::steps_run() == next && wwhd_t60_steps == 1);
    }
    // A reduced display budget, an odd pass count and fractional windows.
    for (int cap : {60, 90, 144, 144, 120}) {
        clock.begin(frame * hy::Clock::period, cap, 0, hy::window);
        const int count = hy::window.count;
        wwhd_t60_world60 = 1;
        for (int i = 1; i <= count; ++i) {
            const bool hold = i < count;
            const auto old = hy::sampleKey(frame);
            const auto next = t60::steps_run() + 1;
            const bool read = clock.inputStep(true, hold, i - 1, count, false, wait);
            const auto sample = hy::inputSample(frame);
            if (!hold) ++frame;
            t60::pass_begin(true, hold, hold ? i : 0, count, frame);
            assert(read == hy::step());
            if (read) {
                assert(t60::steps_run() == next && sample.key == (hy::inputTag | next));
                assert(sample.half && wwhd_t60_steps == 2);
                // During execution the scene can already have cleared
                // world60. A query must never advance the current key.
                clock.inputStep(true, hold, i - 1, count, true, wait);
                assert(hy::sampleKey(frame) == sample.key);
            } else assert(sample.key == old);
        }
    }
    assert(waits == 10);
    wwhd_t60_world60 = 0;
    assert(!clock.inputStep(true, true, 0, 2, false, wait));
    t60::pass_begin(true, true, 1, 2, frame);
    assert(clock.inputStep(true, false, 1, 2, false, [&](int64_t when) {
        assert(when == clock.origin + hy::Clock::period);
    }));
    assert(!hy::inputSample(frame).half);
    t60::pass_begin(true, false, 0, 2, ++frame);
    assert(wwhd_t60_steps == 1);
}

int main() {
    hy::request(true, 120);
    assert(hy::latch());
    controllerGate();
    int rem = 0;
    hy::window.plan(120, rem);
    auto m = input_map::Mapping::defaults();
    m.pad[input_map::kB] = input_map::kPadY;
    m.pad[input_map::kX] = input_map::kPadA;
    m.pad[input_map::kMenuConfirm] = input_map::kPadA;
    m.pad[input_map::kMenuBack] = input_map::kPadB;
    input_map::set_current(m, false);
    const auto south = mapped(m, input_map::kPadA);
    const auto east = mapped(m, input_map::kPadB);
    auto alt = input_map::Mapping::defaults();
    alt.pad[input_map::kMenuConfirm] = input_map::kPadRightPaddle1;
    const auto only = mapped(alt, input_map::kPadRightPaddle1);
    for (bool play : {false, true}) {
        for (int phase : {0, 1}) {
            tap(south, input::kX, input::kA, phase, play);
            tap(east, input::kA, input::kB, phase, play);
            tap(only, 0, input::kA, phase, play);
        }
        switchContext(south, play);
    }
    cancelRead(south);
    invalidation(south);
    // A held confirm must not swallow a fresh back press in the same read.
    input_map::MenuGate mixed;
    assert(mixed.apply(south, true, hy::active()) == input::kX);
    assert(mixed.apply(input_map::combine(south,east), false, hy::active()) == input::kB);
    input_map::MenuGate legacy;
    assert(!legacy.apply({}, true) && !legacy.apply(south, false));
    for (const auto& down : {south, east, only}) {
        for (bool play : {false, true}) freshContext(down, play);
        for (bool poll : {false, true}) capDuringRead(down, poll);
    }

    // Independent buttons and bounded stalls retain their final state.
    Pad pad;
    pad.poll();
    pad.poll({1});
    pad.poll();
    pad.poll({3});
    for (unsigned tick = 1; tick <= 3; ++tick) {
        hy::beginInput(tick, true);
        assert(pad.read().buttons == (tick == 2 ? 2 : 3));
    }
    pad.poll({}, false);
    pad.poll();
    for (unsigned i = 0; i < 40; ++i) pad.poll(i & 1 ? south : PadState{});
    for (int i = 0; i < 5; ++i) {
        hy::beginInput(4 + i, true);
        const auto p = pad.read();
        assert(menu_buttons(p) == (p.buttons ? input::kA : 0));
    }
    assert(pad.read().buttons == input::kX);
    puts("Hybrid buttons: both phases, repeated reads, remapping, menu handoff and invalidation OK");
}
