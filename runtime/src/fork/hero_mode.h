// FORK: one-shot changes to the difficulty of the Quest Log in play.
#pragma once
#include <cstdint>
#include <mutex>

namespace fork_hero {

// SaveMgr holds three disk records followed by the live record. Only the
// game's regular save operation should copy the latter to a disk slot.
constexpr uint32_t liveFlags = 3 * 0x10;
constexpr uint32_t difficulty = 6; // hdSaveSlotFlags_c::mLoaded

struct View {
    uint64_t revision = 0;
    int slot = -1;
    bool enabled = false;
};

class Control {
    std::mutex mutex;
    View shown;
    uint32_t holder = 0;
    bool pending = false;
    bool original = false;

public:
    View view() {
        std::lock_guard lock(mutex);
        return shown;
    }

    // Overlay thread. Show the requested value even while F1 pauses play.
    void request(View from, bool enabled) {
        std::lock_guard lock(mutex);
        if (shown.slot < 0 || from.revision != shown.revision || from.slot != shown.slot) return;
        shown.enabled = enabled;
        pending = enabled != original;
        ++shown.revision;
    }

    // Also cancel on same-slot state restores, even if the flag is identical.
    void reset() {
        std::lock_guard lock(mutex);
        holder = 0;
        shown = {shown.revision + 1, -1, false};
        pending = false;
    }

    // Game thread. Recheck the original value and file identity before writing.
    // An external change wins and becomes the new checkbox state.
    template<class Read, class Set>
    void service(uint32_t card, int slot, Read read, Set set) {
        const uint32_t live = card + liveFlags;
        const int value = card && slot >= 0 && slot < 3 ? read(live + difficulty) : -1;
        if (value != 0 && value != 1) {
            reset();
            return;
        }
        bool wanted;
        {
            std::lock_guard lock(mutex);
            if (holder != card || shown.slot != slot || original != bool(value)) {
                holder = card;
                original = value != 0;
                shown = {shown.revision + 1, slot, original};
                pending = false;
            }
            if (!pending) return;
            wanted = shown.enabled;
            original = wanted;
            pending = false;
        }
        // Never hold the UI mutex across a guest call.
        set(live, wanted);
        if (read(live + difficulty) != int(wanted)) reset();
    }
};

inline Control control;
} // namespace fork_hero
