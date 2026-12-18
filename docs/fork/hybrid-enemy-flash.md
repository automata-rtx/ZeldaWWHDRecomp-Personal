# Hybrid enemy lighting

The Dragon Roost Cavern report includes enemies standing still and walking
without taking damage. An offline test reproduced alternating bright and
dark **inputs to the draw** without a hit. The room and rendered pixels have
not been checked.

## First divergence

Hybrid runs its first physical step on an interpolation hold pass. In
`d_a_bk_exec.cpp::daBk_Execute` and `d_a_mo2_exec.cpp::daMo2_Execute`,
`bk_t60_first()` selects that step for the frame's only
`settingTevStruct` call. Keese (`d_a_ki_execute.cpp::daKi_Execute`) and
Miniblins (`d_a_pt.cpp::daPt_Execute`) use `t60c::first()` the same way.
Their draws pass the actor's existing TEV state to `setLightTevColorType`.

Before the fix, `test_aids.cpp::hook_025626A4` asked
`interp.cpp::interp_tevstr_keep` to save the old 0x1C8 bytes during that
execute. The first picture got the new light. At the start of the next
pass, `tevstr_put_back` restored the old light, even if that pass was the
closing gameplay step. The closing execute skipped lighting. This cycle
could repeat indefinitely. With a controlled C0 red change from 240 to
24, the idle Bokoblin at 60 fps alternated 24 and 240 every picture.
At higher caps an extra picture can be the first stale one.

The runtime now skips saving only during a Hybrid sub-step execute outside
a draw, for the executing process's own `fopAc_ac_c::tevStr` (+0x110),
with `base_process_class::mProfName` (+0x0E) equal to Bokoblin (0xBD),
Moblin (0xBC), Keese (0xD7) or Miniblin (0xF7). Draw-only calls still
restore their changes. Darknut and ChuChu lighting runs on the closing
step and needs no exception here.

Keep the single pre-move lighting sample. The point-light code in
`d_kankyo_6.cpp::settingTevStruct_plightcol_plus` can consume a random
number before AI decisions. Resampling on every picture could advance
light state and shift enemy decisions. Before changing that cadence,
measure light position and color on a moving path past a torch and check
random consumption and attack decisions across both steps and output caps.

## Offline regression

Run `./tests/hybrid_enemy_flash.ps1` from the parent checkout. The fixture
compiles the four lighting call sites, process scopes, runtime hook,
save/restore routines and `copyTevWorkColors` against the guest layouts.
It supplies controlled environment registers and positions in blank memory.
It checks every picture across six intervals at 60, 90, 120, 144 and 240
fps, stationary and moving. The last sampled registers and position must
persist until the next sample. All comparisons use exact bytes or small
exactly representable integers. Each interval must issue one lighting call.

| Check | Before | After |
| --- | ---: | ---: |
| Incorrect picture inputs | 760 / 1040 | 0 / 1040 |
| Incorrect retention or rollback | 4 / 15 | 0 / 15 |

Controls cover non-Hybrid execution, unrelated profiles, a different
actor's TEV and repeated writes during standalone and nested draws.
The white fog writes from `c_damagereaction.cpp::enemy_ice` serve as a
distinct prior state. This checks that a fresh sample can replace the fog
and temporary draws can leave it intact. It does not exercise damage
delivery, the full light calculation or GPU submission. No damage,
protection, freeze or light-arrow timers changed.

For a later authorized check in Dragon Roost Cavern, observe an idle enemy
and a patrol near a torch at 60 and 120 fps. Compare consecutive frames
through the first and closing steps, then verify intended hit effects
separately. If brightness still alternates with stable TEV inputs, inspect
the material and submitted light parameters before widening the exception.
