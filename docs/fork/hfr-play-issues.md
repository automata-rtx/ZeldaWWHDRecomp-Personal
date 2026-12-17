# High-rate movement and gameplay

In **F1 → Graphics → Frame rate**, select true logic in the decomp build.
Both switches below default on. Compare one at a time at the same location.

| Switch | What changes | How to compare |
|---|---|---|
| Smooth Link's running pose (`fork.smoothStride`) | Blends the body, feet and attachments between the same frame ends during continuous running or strafing. Off limits this correction to stalled animation clocks. | Run straight, strafe and circle with the follow camera. |
| Smooth free camera at rest (`fork.smoothFreeCamera`) | Uses recorded camera positions after the right stick centres while manual camera mode is still active. | Turn to a fixed angle, release the stick and run tight circles. Returning to follow mode ends the comparison. |

Playtests confirmed smoother running and follow camera movement, removal
of the steep-orbit wobble, visible Wind Waker notes and smooth thrown sticks
and swords. The latest free camera, hand placement and wall climb changes
still need gameplay checks.

## Drawing Link and the camera

`runtime/src/t60/t60_draw.cpp` and `t60_draw_ratiopic.h` apply the following
corrections from `runtime/src/fork/`. They affect the picture independently
of steering and collision.

- `cam_smooth.h` and `link_root.h` use the same horizontal arc for steady
  circular motion. Abrupt turns and irregular samples fall back to the
  ordinary curve. Cuts and missing history skip the root correction.
- `motion.h` checks action and animation continuity. A successful full
  pose blend already places the feet. Applying the step correction again
  can make them jump. `link_hands.h` matches the separate HANDS slots to
  the same actor's final wrist matrices in the same pass.
- The camera follows the frame-end centre and distance while using the
  latest stick direction for the orbit. Recomputing up against the final
  view prevents unintended roll. See [camera release](hfr-sky-sea.md#camera-release).
  `cam_floor.h` eases the centre onto the floor's motion while Link is held
  at 30 Hz on a moving platform.

## Right-stick timing

In [Hybrid 60](hybrid-60.md), **F1 → Controls → Camera → Direct right-stick
camera** bypasses two horizontal filters. The player confirmed quicker
response with it enabled. `fork/hybrid_direct.h` defaults it on and saves
the Hybrid preference separately. Compare reversals and stops against
the filtered setting. Aiming and [gyro](controller-gyro.md) are separate.

In true-logic play, `fork/camera_delta.h` samples a monotonic clock once
per logic update. Both cameras and Link's aiming call use that interval.
The first sample and gaps over 50 ms use one nominal step to avoid a jump.
The 30 Hz path, scripted test input and synthetic mouse turns keep their
original timing. A render-only pass adds no movement.

The decomp's `d_camera_delta_t60.h` keeps manual turns and stick-driven
aiming from being replayed from the start of each 30 Hz interval. Aim
chooses its restore policy at the first step. The game still checks stick
versus [gyro](controller-gyro.md) on every aim call. Stick pitch and the
player's accumulated yaw use elapsed time. The camera's own yaw is an offset.
Fractional angles carry across consecutive updates of the same camera.

Set `WWHD_FORK_CAMERA_DT=0` before launch for the previous stick behavior.
Compare a held turn, reversal and release at 30 and true 60/120. Repeat
in first person at unchanged zoom, then centre the stick and try gyro.
Check a frame-rate drop during the turn and the switch back to follow mode.
These comparisons still need a playtest. `camera_delta_test.cpp` checks
the timing math, fractional angles, release and gyro handling offline.

## Game timing

Game-side files below are in `decomp/wwhd_src/`. Compare with 30 fps from
the same position before changing collision tolerances or action timing.

| Area | Handling | Key files |
|---|---|---|
| Jumps and side hops | Rising jumps bypass the walk-off correction and discard stale landing history. A final-step hop gets its full vertical launch once, matching sideways movement. | `d_a_player_stepdown_t60.h`, `d_a_player_landline_t60.h`, `d_a_player_main_03.cpp` |
| Steering | Reversal checks use the full-frame heading. The original turn limits and intentional quick turns remain. | `d_a_player_main_03.cpp`, `d_a_player_heading_t60.h` |
| Walls and vines | True logic holds the climb and pull-up on the original clock. [Hybrid](hybrid-60.md) checks headroom after each eligible step and follows a supported moving wall or landing surface through the pull-up. Unverified carriers retain the hold. | `d_a_player_main_06.cpp`, `d_bg_s.cpp`, runtime `fork/wall_climb.h` |
| Baton and bottles | Keep a judged note visible to the metronome through frame end. Respect the next update for song completion and the bottle animation before fairy release. | `d_a_player_main_04.cpp`, `_06.cpp`, `_07.cpp` |
| Late presses | Carry a late edge to the next UI read, then remove the carried bits before actor input. Advance position history through single-step frames. | `sead/InputState_t60.h`, `sead/InputState.cpp`, `f_pc/f_pc_executor.cpp` |
| Contact | Submit the flying hook tip's sweep after the wall check. Only frame-end rider contact starts a stair collapse. | `d_a_hookshot.cpp`, `d_a_obj_stair.cpp` |
| Thrown items and sails | Interpolate flight and bounce even when the carry flag remains set. Blend cloth positions and normals between frame ends. | `d_a_boko.cpp`, `d_a_sail_t60.h` |

## Regression checks

- Try uphill and flat hops, jump attacks and backflips. Climb vines straight
  and diagonally, then test a blocked ledge and a clean pull-up.
- Open and close Link's hands, guard, carry and throw. Turn the camera
  while standing on a moving deck. The pirate ship case remains unverified.
- Check song teaching, quick menu presses during rate changes, fairy
  release, hookshot impacts and collapsing stairs. A possible duplicate
  sword hit has no confirmed reproduction.

## Diagnostics

Set `WWHD_FORK_MOTION_LOG` to a file path. Match Link logic (`L`), camera
(`C`) and body root (`M`) by world time. A single pass can draw older
positions than the newest input. For `WWHD_T60_DRAWLOG` use
`python tools/fork/drawlog_stats.py DRAWLOG [--link OWNER_HEX]`. Stops and
direction changes also produce uneven distances in this report.

For isolation set one environment variable to `0` before startup.

- Camera and pose — `WWHD_FORK_CAM_BASE`, `WWHD_FORK_CAM_SMOOTH`,
  `WWHD_FORK_CAM_FLOOR`, `WWHD_FORK_LINK_POSE`, `WWHD_FORK_LINK_ROOT`
- Player actions — `WWHD_FORK_LIFTOFF_JUMP`, `WWHD_FORK_HOP_ARC`,
  `WWHD_FORK_WALL_CLIMB`, `WWHD_FORK_TACT_NOTE`
- Sail cloth — `WWHD_FORK_SAIL_FRAMEEND`
