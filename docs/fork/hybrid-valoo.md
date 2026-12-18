# Valoo in Hybrid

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

`note_execute` retains the latest execute time. `note_picture` applies
only to the current pass. The summit's whole-frame guard marks the
midpoint execute as a picture. At 120 fps the following display-only pass
still sees the midpoint time. Recording the old pose there creates a false
sample halfway to the next pose. For a joint moving from 24 to 48, the next
four draws become **24, 24, 36, 48**. The linear path is **30, 36, 42, 48**.
`daDr_Draw` now renews the marker on display-only passes in paired Hybrid.

Dr2 has a genuine Hybrid midpoint for other models. Its unchanged body
could enter history on the midpoint itself, even at 60 fps. `dr_draw`
marks only the final submission on non-closing passes. The marker is
process-wide for the rest of that pass. Keep the body last. Review this
ordering if `daDr2_Draw`, `daDr2_Execute`, `picture_step` or `model`
changes. A shared fix for display-only passes could supersede the summit
workaround. Dr2 still needs to distinguish the body from the moving tail.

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
