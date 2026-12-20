// Synthetic card records only. No save files or running game required.
#include "fork/hero_mode.h"
#include "d/hd_save_holders.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "flags.inc"
extern "C" __declspec(dllimport) void* __stdcall VirtualAlloc(void*, size_t, unsigned long, unsigned long);
void ppc_trap(Cpu*, uint32_t) { std::abort(); }

// Execute the real rename service through the Hero Mode call. Simulate the
// regional address table and dispatch only the difficulty setter.
namespace handoff {
namespace mem { constexpr uint32_t kMem2Start = 0x10000000, kMem2End = 0x50000000; }
namespace ss { bool playing = false; bool in_gameplay() { return playing; } }
static uint32_t GD(uint32_t a) { return a + 0x100; }
static uint32_t GC(uint32_t a) { return a + 0x200; }
static uint32_t ld32(uint32_t a) { return gabi::load<u32>(a); }
static uint8_t ld8(uint32_t a) { return gabi::load<u8>(a); }
static int calls = 0;
static void guest_call(Cpu*, uint32_t fn, std::initializer_list<uint32_t> args) {
    assert(fn == GC(0x0271FC70) && args.size() == 2);
    assert(args.begin()[0] == 0x100012f0 && args.begin()[1] <= 1);
    gabi::at<hdSaveSlotFlags_c>(args.begin()[0])->setLoaded(args.begin()[1]);
    ++calls;
}
#include "handoff.inc"
static void test() {
    Cpu cpu{};
    auto& ui = fork_hero::control;
    auto* record = gabi::at<hdSaveSlotFlags_c>(0x100012f0);
    assert(VirtualAlloc(PPC_MEM_BASE + 0x101f0000, 0x10000, 0x3000, 4) == PPC_MEM_BASE + 0x101f0000);
    gabi::store<u32>(GD(0x101F84DC), 0x10000000);
    gabi::store<u8>(0x100012b0, 2);
    service(&cpu);
    assert(ui.view().slot == -1);
    ss::playing = true;
    service(&cpu);
    assert(ui.view().slot == 2 && !ui.view().enabled);
    ui.request(ui.view(), true);
    service(&cpu);
    service(&cpu);
    assert(calls == 1 && record->isLoaded());
    ui.request(ui.view(), false);
    gabi::store<u8>(0x100012b0, 0);
    service(&cpu);
    assert(ui.view().slot == 0 && calls == 1 && record->isLoaded());
    ui.request(ui.view(), false);
    service(&cpu);
    assert(calls == 2 && !record->isLoaded());
    ui.request(ui.view(), true);
    ss::playing = false;
    service(&cpu);
    assert(calls == 2 && !record->isLoaded() && ui.view().slot == -1);
}
} // namespace handoff

int main() {
    constexpr uint32_t base = 0x10000000;
    assert(VirtualAlloc(PPC_MEM_BASE + base, 0x10000, 0x3000, 4) == PPC_MEM_BASE + base);
    handoff::test();
    using Holder = hdSaveHolders_c;
    using Flags = hdSaveSlotFlags_c;
    static_assert(offsetof(Holder, mSlotFlags) == 0);
    static_assert(sizeof(Flags) * Holder::SLOT_COUNT == fork_hero::liveFlags);
    static_assert(offsetof(Flags, mLoaded) == fork_hero::difficulty);
    for (int slot = 0; slot < Holder::SLOT_COUNT; ++slot) {
        for (bool before : {false, true}) {
            auto& flags = *gabi::at<std::array<Flags, Holder::ARRAY_COUNT>>(base);
            std::memset(PPC_MEM_BASE + base, 0, sizeof flags);
            for (int i = 0; i < Holder::SLOT_COUNT; ++i) {
                flags[i].mProgress[1] = 10 + i;
                flags[i].mCreated = 1;
                flags[i].setLoaded(i == slot ? before : !before);
            }
            auto& live = flags.back();
            live.copyFrom(&flags[slot]);
            std::array<unsigned char, sizeof flags> expected;
            std::memcpy(expected.data(), flags.data(), sizeof flags);
            fork_hero::Control control;
            int writes = 0;
            auto read = [&](uint32_t addr) {
                assert(addr == base + 0x36);
                return int(gabi::load<u8>(addr));
            };
            auto set = [&](uint32_t addr, bool value) {
                assert(addr == base + 0x30);
                ++writes;
                gabi::at<Flags>(addr)->setLoaded(value);
            };
            auto poll = [&] { control.service(base, slot, read, set); };
            auto click = [&] { control.request(control.view(), !control.view().enabled); };
            assert(control.view().slot == -1);
            poll();
            assert(control.view().slot == slot && control.view().enabled == before);
            click();
            assert(control.view().enabled != before);
            click();
            poll();
            assert(!writes);
            click();
            poll();
            poll();
            expected[0x36] = !before;
            assert(writes == 1 && live.isLoaded() != before);
            assert(!std::memcmp(flags.data(), expected.data(), sizeof flags));

            // Regular save and reload. Neighbouring logs and unrelated bytes survive.
            flags[slot].copyFrom(&live);
            expected[slot * 16 + 6] = !before;
            assert(!std::memcmp(flags.data(), expected.data(), sizeof flags));
            live.setLoaded(before);
            live.copyFrom(&flags[slot]);
            poll();
            assert(live.isLoaded() != before && control.view().enabled != before);
            assert(writes == 1);

            // A queued request or a stale UI snapshot must not cross a restore.
            auto stale = control.view();
            click();
            control.reset();
            poll();
            control.request(stale, before);
            poll();
            assert(writes == 1 && live.isLoaded() != before);
            live.setLoaded(before);
            poll();
            assert(control.view().enabled == before);
            click();
            control.service(base, (slot + 1) % 3, read, set);
            assert(writes == 1);
            poll();
            click();
            control.service(base + 0x1000, slot, [before](uint32_t){ return int(before); }, set);
            assert(writes == 1);
            poll();
            click();
            live.setLoaded(2); // Unknown data must never be silently normalized.
            poll();
            assert(writes == 1 && control.view().slot == -1);
            live.setLoaded(before);
            for (int invalid : {-1, 3, 255}) {
                poll();
                click();
                control.service(base, invalid, read, set);
                assert(control.view().slot == -1 && writes == 1);
            }
            poll();
            click();
            control.service(0, slot, read, set);
            assert(control.view().slot == -1 && writes == 1);
        }
    }
    std::puts("PASS Hero Mode, all Quest Logs, both directions, save and restore, cancelled and stale requests");
}
