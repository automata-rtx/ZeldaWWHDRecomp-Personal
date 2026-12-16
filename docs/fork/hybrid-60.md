# Hybrid 60 Hz (experimental)

**F1 → Graphics → Frame rate → Hybrid 60 Hz (experimental)** in the Windows
decomp build. Start with a 120 fps cap. Uncheck to restore the previous
rate, or choose another rate directly. The mode starts off. It uses the
same save and settings file as True 120.

## What changes

- Link and eligible actors get two gameplay updates per original frame in
  normal play. True 120 requests four. An input that arrives between updates
  may wait longer for a physical response in Hybrid.
- The output cap is independent, from 60 to 240 fps. Extra pictures blend
  the world. Free look and aiming sample pending input for a visual correction
  between steps. Aim checks and collisions use the simulated view.
- Menus, scripted sequences, loading and specific contacts can still use
  30 Hz logic. Conducting, timed switches, combat choices and rewards keep
  their original decision points. Extra pictures must never advance them.
- Under load the scheduler reduces display work first. It still needs to
  run two game passes per original frame. Sustained overload can slow play.
  The guest clock is nominally 59.94 Hz. Controller sampling and gameplay
  have fixed deadlines, independent of the display budget. Late work can
  still delay an update. This is a single game thread.
- Hybrid bypasses unchanged-draw replay. The scene draw runs collision and
  the midpoint replaces the recorded display lists. The Vulkan recording
  worker can stay on. Other modes retain the user's replay preference.

## Implementation and coverage

| Area | Code and invariant |
|---|---|
| Selection | `overlay/overlay.cpp`, `gfx/vulkan/overlay_sdl.cpp`, `fork/hybrid.h`. Store `fork.hybrid60` and `fork.hybridFps` separately. `WWHD_FORK_HYBRID_FPS=120` forces a session without saving the override. |
| Scheduling | `interp.cpp`, `fork/hybrid_clock.h`, `t60/t60.cpp`. Read input at the physical deadline. Each step owns the first picture after it. Pace the handoff to the painter separately. Keep an unfinished pair on its original rules across a mode switch. |
| Input and camera | `fork/hybrid_buttons.h`, `fork/hybrid_camera.h`, `mods/camera.cpp`, `t60_camera_input.cpp`, `t60_draw.cpp`. Consume stick and mouse movement once per step. Sample extra views by time, including longer intervals on held surfaces. A missing live sample is distinct from a release. |
| Presentation | `fork/hybrid_present.h` protects simulation during Vulkan backpressure. `cheapib.cpp` bypasses replay. `interp_fx.cpp` samples particle and emitter history at the displayed time, including exact half and final frames. |
| World | `d_s_play_8.cpp` and `f_ap_game.cpp` separate simulation from display. `d_stage_4.cpp` advances room darkness in half increments. `d_cc_mass_s.cpp` skips discarded midpoint registrations before they can spend random numbers. |
| Link | `d_a_player_contact_hybrid.h`, `d_a_player_hybrid.h` and the crawl, wall and landing helpers. Split ordinary air steering, open crawling and free knockback. Preserve the landing segment and any wall catch. |
| Body contact | `fork_contact_server.h` and `d_cc_s.cpp`. Resolve isolated Link contacts with Moblins, Bokoblins and ChuChus and isolated Moblin pairs. Subtract outstanding push and validate both identities. Credit only travel that survives terrain correction. |
| Moving surfaces | `fork_lift*.h`, `fork_surface.h`, `fork_passenger*.h`, `d_bg_s.cpp`. Hbrf1, Hlift, eligible Hmlif routes, descending leaf lifts and the running Windfall wheel. The wheel updates six meshes, ten side cylinders and five hanging spheres. Carry uses rider-specific matrices and yaw. A zero carry event preserves Link's physical midpoint without adding the displacement twice. |
| NPCs | `fork_npc.h` splits eligible ground movement and terrain checks in bmcon1, kk1_b, mk, mn, p2, people, pf1, photo, roten, uk and yw1. P2 uses the two goal approaches. Actor-owned static floors qualify. Dialogue, animation distance and event decisions read the original interval. |
| Projectiles | `d_a_projectile_hybrid.h` and the bait, Octorok and falling rock actors. Check terrain at both steps. Do not integrate bait's ground clearance as upward velocity or deliver a second impact. |

## Remaining original-rate work

- Attack registration, damage and puzzle callbacks retain their original
  windows. Extra registrations can consume a target twice or change which
  hit wins. The vegetation attack sweep prepares one list per original frame.
- Body separation uses the original path for crowded or ambiguous pushes.
  The game combines several sources into one displacement. Debiting the
  whole sum against a single opponent would lose other contacts.
- Crawl constraints and scripted knockback can reposition Link or disable
  wall checks. A second correction can push him through a wall. Event-driven
  NPC placement, rope attachments and externally pushed drops need their
  owner's transforms or displacement before their motion can be divided.
- Only the actual carrier can inherit Link's slowdown. Untracked attachments
  can still hold their own surface. Pirate ships and rafts need deck-specific
  boarding, yaw and attachment tests. Balance platforms use rider feedback.
  Bridges and boss sand require vertex or heightfield history. The rigid
  history alone cannot solve those cases. See the [surface study](hfr-moving-surfaces.md).
- NPCs outside the listed paths need a movement source and a contact
  audit. For example, Ba1 can suppress its mover, Ko1 and Ob1 have a
  second movement routine, Kf1 latches floor flags before correction,
  and Tc saves the full correction for later use. Splitting just the
  shared call would change those inputs. Static actors can call the same
  mover without ever assigning a walking speed. Other unreviewed actors
  are unfinished work, not intentional 30 Hz exceptions.

## Reproduce the checks

`pwsh -File tools/fork/hybrid-check.ps1` runs without the game. This covers
scheduler and input tests, actor-source timing checks, and isolated gameplay
functions with simulated engine services. The conducting tests deliberately
break three timing guards and require each regression to be detected.
`python -B tools/fork/hybrid_audit.py --list` lists remaining review leads.
A matching source pattern alone gives no gameplay guarantee.

The commands below **run the game** in hidden windows. Use only with
permission. Run one at a time. Each test starts from an isolated copy
of the small dev save in `build/hybrid-scenario` and uses the live dev shader
cache in place. The route expects a playable first slot. Verify actual
movement and the active mode before drawing conclusions.

```powershell
$control = ./tools/fork/hybrid-scenario.ps1 -Mode 30 -Origin 700
$a = ./tools/fork/hybrid-scenario.ps1 -Mode hybrid -Fps 120 -Origin 700
$b = ./tools/fork/hybrid-scenario.ps1 -Mode hybrid -Fps 144 -Origin 700
python -B tools/fork/hybrid_verify.py $a.directory --scenario 10 --fps 120 --actors --turn --baseline $control.directory
python -B tools/fork/hybrid_verify.py $b.directory --scenario 10 --fps 144 --actors --turn --peer $a.directory
$swap = ./tools/fork/hybrid-scenario.ps1 -Mode switch -Origin 700
python -B tools/fork/hybrid_verify.py $swap.directory --scenario 10 --switch
```

Use `-Hops` on both sides for a second route with ZL and timed A presses.
Use `-Mode true60` and `-Mode true120` for legacy controls. The switch
script uses the request path behind the checkbox. It checks gameplay
steps and the camera timeline, leaving the actual UI for hands-on testing.

## Verification on 2026-12-16

The revised build passed the offline suite, including all 181 integer caps,
variable budgets, actor harnesses, 61 runtime tests, 13 trace tests and 19
source checks. A new `--turn` check measures angular speed in the walking
script's steady turn. It rejected the earlier 90, 120 and 144 fps traces
despite their continuous timestamps. Scripted input previously lacked
a live preview sample. The recordings cannot establish live controller
behavior. No gameplay runs have been made with this revision.

### Earlier build only

Windows decomp fast build, Dragon Roost Cavern, ten seconds per route.
The worker was on and unchanged-draw replay was off.

| Check | Observed |
|---|---|
| Walk, turn and release | At caps of 60, 90, 100, 120, 144, 175 and 240, all 600 logged Link and camera samples matched across caps. These are internal updates and draw passes. Hidden runs cannot measure monitor delivery. |
| Original 30 Hz control | On the walking and hop routes, Link's procedure, position, velocity, angles and animation, plus the camera eye, centre and FOV, matched at every original frame boundary to log precision. |
| Four side hops and a backflip | All five landed on the same ticks as the control. The extra midpoint sampled the side-hop peak about 0.3 game units higher. Only level ground was tested. |
| True 120 → Hybrid 120 → Hybrid 144 → True 120 → Hybrid 120 | Found a one-tick jump followed by three repeats returning to True 120. Preserving the recorded endpoint fixed it. The new check fails the original trace and passes the rebuilt one. |
| Offline | 61 selected runtime tests, the fork harnesses, 12 verifier tests and 16 source checks passed. Platform tests use isolated code and simulated contacts. |

**Strict comparison still fails on sound.** Steam vent starts (`0x612E`)
differ from 30 Hz in both Hybrid and existing True 120. Random state
already differed at the start of the route. Vent timers use random delays
and advance once per original frame. The hop comparison also flags the
unused second register of the single-argument targeting wrapper
(`025E1988`). Actual lock and release IDs `081C` and `081D` matched on
the same original ticks. Keep the full comparison enabled. Sound and
random-event parity remain unproven.

## Hands-on checks

For a manual comparison, use the same scene in True 120 and Hybrid capped
at 120. Check circle running, side hops uphill, ledges, turning and releasing
the camera, gyro aim and the baton. Board and leave a moving platform, wait
through a direction change, then switch modes while riding. Check the
relative positions of Link, the camera, nearby objects and the platform.
