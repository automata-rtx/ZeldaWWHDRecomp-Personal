# Shared animation timing and Valoo in Hybrid

## Which model moves

- **Dragon Roost summit.** `true60.h` lists `Dr` as profile `0x00DE`. In
  [d_a_dr.cpp](../../decomp/wwhd_src/d/actor/d_a_dr.cpp), `createHeap` loads
  `Dr/DR1`. `daDr_Execute` (0212A00C) plays the animation and calculates
  the skeleton. The tongue joint (0x20) supplies the eye position and
  breath placement. `daDr_Draw` (02129D28) submits that same model.
- **Gohma rope sequence.** `d_a_himo2.cpp` looks up `Dr2` (0x00DF).
  `new_himo2_move` toggles `mShowDragon`. In
  [d_a_dr2.cpp](../../decomp/wwhd_src/d/actor/d_a_dr2.cpp), `daDr2_Draw`
  (0212AEEC) submits the tail (`mpMorf1`, DR_SIPPO), rock and floor before
  `dr_draw` submits the visible body (`mpMorf2`, DR with DR_BOSS_DEMO1).
  Only the closing draw plays that body animation.

The older dragon label on `Dk` in `true60.h` conflicts with the masked bird
in `d_a_dk.cpp`. The `d_a_demo_dk` entry in `hd-differences.md` also uses
Valoo's name. That actor loads Demo_Dk/DK_L. Neither is the Dr or Dr2
resource path above.

## Why the pose held

`mDoExt_McaMorf::entryDL` calls `mDoExt_modelEntryDL` and then
`mDoExt_drawModel`. Its call to 027F55FC reaches
[`hook_027F55FC`](../../runtime/src/interp.cpp). For an aligned converted
actor, `t60_model` asks [`t60::draw::model`](../../runtime/src/t60/t60_draw.cpp)
for the pose at display time. When it differs from the live pose, the hook
runs view calculation and the uniform update on the blended matrices, then
restores the live matrices.

An actor can mark a midpoint as a picture when it has no new pose.
The old marker expired after one pass while the execute timestamp remained.
At 120 fps a display-only pass could record an old pose at the midpoint.
For a joint moving from 24 to 48, this produced **24, 24, 36, 48**.
The linear path is **30, 36, 42, 48**.

In paired Hybrid, `note_execute` now captures that marker. `repeat_picture`
excludes the repeated pose from joint and draw-word histories on extra draws
of the same step and process. The check follows the actual execute. A gull
under player control can still turn or stop on a real midpoint. A carried
actor can have real placement between whole-frame skeleton poses. Its
recorded midpoint base follows the displayed interval through release.
A teleport cut skips this adjustment. The summit also retains its existing
draw-side marker.

Dr2 has a genuine Hybrid midpoint for other models. Its unchanged body
could enter history on the midpoint itself, even at 60 fps. `dr_draw`
marks only the final submission on non-closing passes. The marker is
process-wide for the rest of that pass. Keep the body last. Review this
ordering if `daDr2_Draw`, `daDr2_Execute`, `picture_step` or `model`
changes. Only markers set before `note_execute` persist. A draw-side
marker must never freeze another model on the next pass.

## Offline evidence

Run `pwsh -File tests/hybrid_valoo.ps1`. The fixture compiles the working
actor functions, the whole-frame guard, runtime draw implementation and
the model handoff with simulated animation, view and upload services.
It also runs the no-game source rewriter and syntax-checks both generated
actors with `GABI_T60` off and on.

Ten original intervals per cap at 60, 90, 120, 144, 175 and 240 fps use a
stationary root and a synthetic joint translating 24 units per interval.
The reference uses the output sample number and cap. The first interval
has only the initial pose. A separate tail moves 0 → 72 → 0 each interval.
Reusing the same addresses with new process IDs must discard old poses.

| Draw sample | Failures using actor functions from decomp `d9f3b6b` | With fix |
| --- | ---: | ---: |
| Summit body | 202/276 | 0/276 |
| Rope sequence body | 211/276 | 0/276 |
| Tail | 0/276 | 0/276 |

The maximum body error fell from 12 to 0.000018311 units. Tail error
peaked at 0.000004360. The bounds allow two float spacings at each
signal's maximum (240 and 72), covering rounded fractions and weighted
sums. The negative control inserts an unchanged midpoint and detects
24 instead of 36. Play counts, lighting updates, the summit countdown,
live pose restoration and the handoff to the simulated uniform update
have exact checks. The fixture also checks that extra draws in legacy
mode and single-step Hybrid leave the marker alone.

The shared fixture also exercises the guards used by Kamome, Hyoi,
WBird and Kargaroc with synthetic motion. Against the old runtime, 362
of 660 model samples and 402 of 660 draw-word samples failed. Both now
pass across all six caps. It checks delayed submission, a real turn and
stop, carrying, release, teleport, mode exit and process replacement.
Independent particles, custom draw packets and unmarked actors require
separate evidence.

## Still to check in play

The fixture measures presentation. It does not establish real asset
motion, collision, audio, GPU delivery or a new gameplay step.
With permission, compare 60, 120 and 144 fps, including a pause and
re-entry. Inspect `WWHD_T60_DRAWLOG` with `WWHD_T60_DRAWLOG_JOINT=32`
on the summit. Check the joint against the two surrounding poses.
A moving joint over the runtime's 400-unit teleport threshold can still
cut the entire model. Verify actual distances before changing that rule.

Keep summit choices and playback together while frame 15 and 34 checks,
random animation selection and breath effects depend on them. Check one
flinch, fire duration and emitter shutdown across an idle transition.
The rope script controls visibility and animation restart. A second play
could finish the sequence early. Check appearance and disappearance on
successive pulls, one restart per reveal and continuous tail and hook
placement during the rock drop.
