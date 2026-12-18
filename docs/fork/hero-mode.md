# Hero Mode

Load a Quest Log and open **F1 → Saves → Save file → Hero Mode**. The
checkbox sits below Link's name. Resume play to apply the change. Hero
Mode doubles incoming damage and suppresses heart drops. Turning it off
restores normal rules. Existing pickups stay as they are.

**Save in-game to keep the change.** The setting belongs to the file you
save. Loading a save state restores its own difficulty. Changing difficulty
leaves second-quest progress alone. The port's Hero Mode achievements read
the same live flag.

## Implementation

[The overlay](../../runtime/src/overlay/overlay.cpp) queues a single change.
[The rename service](../../runtime/src/mods/player_name.cpp) applies it on
the game thread using the game's difficulty setter. The live record follows
the three Quest Logs in SaveMgr. Its byte 6 is called `mLoaded` in the
decomp. The normal save path copies that record to the chosen slot and
handles the checksum. The toggle never edits `cking.sav` directly.

[The controller](../../runtime/src/fork/hero_mode.h) rejects stale requests
when the slot, save pointer or observed difficulty changes. [State
restoration](../../runtime/src/savestate.cpp) cancels pending requests
even when reloading the same slot.

## Verification

Run `tests/hero_mode.ps1` offline. It exercises the game-thread handoff
and HD flag methods on synthetic records in both directions, including
paused clicks, stale requests, invalid data and neighboring slots.

For live verification, compare the same hit before and after a toggle.
Save, return to file selection and reload. Check the box after restoring
an older state. Repeat in the other direction.
