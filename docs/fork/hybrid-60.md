# Hybrid 60 Hz (experimental)

**F1 → Graphics → Frame rate → Hybrid 60 Hz (experimental)** in the Windows
decomp build. Start with a 120 fps cap. Uncheck to restore the previous
rate, or choose another rate directly. The mode starts off. It uses the
same save and settings file as True 120.

**F1 → Controls → Camera → Direct right-stick camera** defaults on in
Hybrid. It bypasses the two horizontal turn filters. Hybrid remembers its
own switch (`fork.hybridDirectCamera`), while other modes keep the mod
profile's choice. Camera speed is shared. [Controller gyro](controller-gyro.md)
has separate precision and zoom sensitivity switches for the telescope and
Picto Box. Both start off.

## What counts as correct

**Ground truth is the original game with every interacting system scaled perfectly to 1000 Hz with zero error.** Hybrid runs at 60 Hz. Given the same inputs and initial conditions, preserve the original uninterrupted trajectory, velocity progression and timing at common elapsed times. Require real intermediate gameplay updates on that path. Bound rounding using actual numerical precision.

- **Different.** A sample closer to the peak records a slightly higher maximum on the same jump. This alone demonstrates no gameplay improvement.
- **Better.** Link reaches the deck between old polls. Geometry confirms the same approach and an earlier valid landing. The rider and script respond correctly. Apply this standard to enemies too.
- **Regression.** A higher arc, longer travel, faster cooldown or premature contact caused by changing the update rate fails. Trace every changed outcome to a specific intervening interaction. Unexplained differences block acceptance.

If Link lands and leaves a zone between two 30 Hz checks, preserve the earlier contact and test the consumer. An entry trigger must receive that event once. A pressure switch may require sustained occupancy. Check both halves of the interval, exit, re-entry and cancellation. Fix missed handoffs at their source.

For the detailed [validation policy](../../decomp/docs/hybrid-ground-truth.md) and [open game-side decisions](../../decomp/docs/hybrid-review.md), use the checked-out decomp submodule. Keep stock and legacy True logic compatibility checks separate.

## What changes

- Link and eligible actors get two gameplay updates per original frame in
  normal play. True 120 requests four. An input that arrives between updates
  may wait longer for a physical response in Hybrid.
- The output cap is independent, from 60 to 240 fps. Extra pictures blend
  the world. Free look and aiming sample pending input for a visual correction
  between steps. Aim checks and collisions use the simulated view.
- A live gameplay scene keeps both simulation steps through menus, messages,
  scripted events, hit stop and pending stage changes. Menu work runs once
  per original frame. A pause still freezes the actors it controls. Hit stop
  keeps its duration and the first resumed frame gets both steps.
- Scene creation, title, teardown and fast-forward can still lack a gameplay
  pair. Some actors still commit on the original clock. Extra checks must
  never spend a second attack roll or reward. Extra pictures only draw.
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
| Input and camera | `fork/hybrid_camera.h`, `mods/camera.cpp`, `t60_draw.cpp`. Consume input once per step. Sample unshaken turns at display time, one physical step ahead of the aligned world when both samples are available. Keep the aligned view on invalid history and whole-frame timing for held cameras. Restore shake once. Fade the lead after the aligned curve reaches the release point. |
| Presentation | `fork/hybrid_present.h` protects simulation during Vulkan backpressure. `cheapib.cpp` bypasses replay. `interp_fx.cpp` samples particle and emitter history at the displayed time, including exact half and final frames. |
| World | `d_s_play_8.cpp` and `f_ap_game.cpp` separate simulation from display. Room darkness advances in half increments. Vegetation samples attacks on both steps. Link, Moblins, Bokoblins and Darknuts can push against trees and bushes between native checks. The plant also receives the contact. Flowers sample cuts, bending and bodies twice. |
| Link | `d_a_player_contact_hybrid.h`, `d_a_player_hybrid.h` and the terrain helpers. Split ordinary air steering, open and straight automatic crawling and free knockback. Use checked positions for landings, ledge departures, step-downs, wall clips, ladder and wall grabs, water entry and surfacing. A predicted position cannot activate a trigger. |
| Ground controls | `d_a_player_walk_hybrid.h` splits the normal ground command. Finish an unchanged turn and speed change on the original curve. A new command spends only its own half. `d_a_player_cut_hybrid.h` separates ground cut input, actual playback, recovery and the combo countdown. A held movement entry can accept a sword press. |
| Targeting and tracking | `fpcEx_Execute` calls `wwhd_fork_lock_step` on the second turn of a live scene. Recheck the button and current target. Only a transition can start another cursor effect. `d_camera_hybrid.h` tracks follow, lock and riding views. Keep the closing camera calculation and discard old samples on a target or style change. |
| Sailing and water | `fork_sailing.h` splits ordinary helm, thrust and travel. The hull reads the current water at each step. `d_a_obj_tide.cpp` moves eligible water meshes between scripted updates. KANKYO runs its wind branch twice. `forkWindChase` preserves the original damping and speed limits across an unchanged pair. Weather decisions, audio and random draws still run once. |
| Climbing | `d_a_player_climb_hybrid.h`, `wwhd_fork_climb` and `fork/wall_climb.h`. Check nearly vertical fixed walls and eligible rigid moving walls after each stroke step. Carry Link once from the last grip, even if the wall moves after him. After the headroom check, transfer the grip to the landing surface for the pull-up. The optional stamina mod charges by elapsed time. |
| Body contact | `fork_contact_server.h` tracks pushes between eligible Link, Moblin, Bokoblin, Darknut, ChuChu, companion, Keese and Stalfos shapes. Respect group masks, weight, clipping and earlier contacts. The seven Stalfos spheres share one actor. Their local centers move during collision checks, but only the other actor spends a push. Native registration limits still apply. |
| Moving surfaces | `fork_lift*.h`, `fork_surface.h`, `fork_passenger*.h`, `d_bg_s.cpp`. Hbrf1, Hlift, eligible Hmlif routes, descending leaf lifts, the running Windfall wheel, balance lifts and eligible pirate ship and raft decks. The wheel updates six meshes, ten side cylinders and five hanging spheres. Carry uses rider-specific matrices and yaw. A zero carry event preserves Link's physical midpoint without adding the displacement twice. |
| Attachments and balance | `fork_passenger_motion.h` tracks rigid contact by rider. Hookshot and embedded arrows follow supported meshes. The attached pirate door updates between script decisions. `d_a_obj_balancelift.cpp` samples signed rider loads per half, deduplicates callbacks and weights the pivot response by time aboard. |
| NPCs | `fork_npc.h` splits eligible ground movement and terrain checks in bm1, bmcon1, btsw2, gp1, kf1, kk1_b, ko1, mk, mn, ob1, p2, people, pf1, photo, roten, tc, uk and yw1. This includes both P2 approaches and ordinary Tc jail walking. Steering previews keep route decisions private. A late stop preserves checked travel. |
| Flight | `d_a_projectile_hybrid.h` and actor helpers split flight and terrain checks for bait, Octorok shots, rocks, arrows, boomerangs, thrown Boko equipment and free drops. A wall stops an arrow immediately. Keep its clipped path for slower receivers before committing wall effects. Reject contacts beyond the tip on both sides. |
| Pickups | `fork_pickup_server.h` and `d_a_item_hybrid.h`. For eligible field items, keep accepted claims even if another attack overwrites the hit. In the same check, direct collection wins, then Link's sword, then a new boomerang claim. A returning item keeps its owner until delivery or cancellation. |
| Sound | `d_s_play_8.cpp` and `t60_audio.cpp`. Allow sound starts inside a physical midpoint collision callback. Suppress repeated draw sounds outside the callback. Keep the mixer and fades on their existing clocks. |
| Pursuit | `d_a_bk_exec.cpp` and `d_a_bk_fight.cpp`. Use the same Bokoblin's preceding midpoint eye for the closing pursuit checks. A single real obstruction can still end pursuit immediately. |
| Knockback | `c_damagereaction.cpp` starts a Bokoblin or Moblin launch at the hit. Discard pre-hit displacement and floor corrections for a closing-step throw. Keep real collision checks and the original move-before-gravity arc. |
| Combat | `fork_blade_server.h` and `fork_enemy_server.h`. Check Link's sword and spin, Moblin swings including jail guards, Bokoblin first and special strikes, Darknut swings, palm, kick, jump and spin, and ChuChu jumps and active electric contact. Respect each attack window. A rejected contact leaves the strike available. An accepted shield contact counts. |
| Blade traps | `d_a_obj_trap.cpp` advances patrol, chase, wall and block probes, recoil, the mesh and the attack cylinder each half. `fork_enemy_server.h` admits Link's body and saves the direction at impact. Count a sustained contact once and preserve recovery. Other targets use the closing collision check. |
| Deforming floors | Rope bridges and both SK2 lily-pad variants update collision on each physical step. `fork_passenger_deform.h` keeps each rider's previous triangle. Light bridges check the switch and tower stairs check loss of support each half when eligible. See [moving surfaces](hfr-moving-surfaces.md#hybrid-floor-coverage). |
| Puzzles | `fork_puzzle.h` and the swtact, tag_event, swattack and swhit0 actors check song eligibility, entry and hit switches on both halves. Preserve a brief valid entry through queue rejection and retire it on acceptance or cancellation. A held song gives one activation. Crystal cooldown and expiry follow the start phase. |

### Additional physical steps

These paths run in Hybrid gameplay. [Offline checks](../../tests/hybrid_actor_validation.md#additional-hybrid-fixtures) use simulated engine services. Live checks are pending.

| Area | What updates on the extra step | What still needs a full interval and how to check it |
|---|---|---|
| Keese | Flight, pursuit, circling, reserve, lunges, recoil and live poses, including active burning. Split body pushes follow the native collision groups. | Group and path choices can roll new targets. Freeze and shrink replace motion. Check wake-up near a wall, floor contact during flight, a final bite, shield recoil and thaw. |
| Stalfos | Patrol and combat movement, body and weapon joints, guard facing, detached travel, head hits and both reassembly routes. Use actual timer decrements through hit stop. | Only the action can change animations, attach parts or award a kill. The extra joint evaluation needs the callback-free body rig. Check a moving guard, spin past a wall, kick, last vulnerable head hit and one reward. |
| Link | Five airborne combat checks track elapsed motion from launch. External impulses can interrupt that interval. A checked landing reaches the battle procedure before the next cut decision. | Animation and enemy state still decide whether a parry succeeds. Compare a clean jump with a slope landing, an interrupted rise and a parry near the end of the window. |
| Medli and Makar | Controlled steering, movement, body pushes, moving floors, brief landings, radial and directional wind for Medli, propeller descent, braking and bounce for Makar. | Both input samples feed one action decision. Launch, cancellation and landing effects must fire once. Check a quick reversal, landing then sliding off an edge, gust entry and control loss during flight. |
| Rope and ice lifts | Collision meshes, individual rope contacts, rider changes, geyser support in either actor order, wind direction on boarding and ice traction. | Route and break events need a single owner. Cut the final rope, leave a geyser, board during a gust and add another rider while Link tilts the ice. Check carry, impulse direction and a single break. |
| Pressure and light | Yellow, Iron Boots and flat plates sample pressure and travel. Shield, harp and mirror rays use updated geometry and accumulate valid light from multiple sources. | Keep one save write per activation and advance lamp fades and animation once at full duration. Check release and re-entry during effects, a moving blocker and two rays arriving in reverse order. |

### Control and sailing checks

- Push into a wall, release and re-enter. Climb starts can respond on either step. Delayed jumps and grabs still require the original contact duration. Unsafe attachments and unequipping can still hold the climb until the next full update.
- Turn while walking, brake during a stride, tap lock-on and queue a cut near recovery. Compare distance, attack timing and the target's response. The draw history accepts a midpoint only when the settled automatic camera reports a checked view. Verify a pillar crossing and a switch from lock-on to manual aim.
- Steer in changing wind, switch sails and jump across a crest. A continuous wind ramp must produce the same boat speed and distance in either actor order. A new wind command can alter only the remaining travel. Check for a single landing impulse and splash.

### Deku Leaf gust

The Forbidden Woods crash occurred while drawing Link's gust (`YUCHW00`).
A swing can make the gust visible before the first full travel update binds
its animation. Each visible draw now binds the current Link's pose before
J3D reads the shared model's root. Drawing never advances the animation,
gust timer or collision. This applies in every mode.

`tests/hybrid_rope_lifts.ps1` exercises the draw and binding with stale,
missing and current animation data. In play, change rooms and blow at a
spinner immediately, then repeat with a flying enemy nearby. Check for
one gust per swing and normal platform movement. The Forbidden Woods
crash retest passed on the December 20 build.

### Sailing visuals

- **Wind arrow.** Hybrid schedules `WIND_ARROW` (0x16) with the ship at 60 Hz. The arrow reads the live ship position and heading, then points along the wind. Both models use the same display time. The old frame-end anchor cache remains exclusive to legacy modes. Changing the wind, dismounting or an event can hide the arrow. Its first visible pose starts fresh after a gap.
- **Sail.** The King of Red Lions rebuilds the sail shape and both sets of lighting normals at 60 Hz. Each step reads the current wind, heading and amount of cloth unfurled. The renderer blends between these poses once. Opening, flutter and Swift Sail changes keep their original pacing. See [sail timing](hfr-sky-sea.md#king-of-red-lions-sail).
- **Seagulls and other actors.** The [shared animation fix](hybrid-valoo.md) excludes repeated poses from interpolation when the actor reports a picture-only update. Genuine intermediate poses still count. AI and animation events keep their existing clocks.

At 120 fps, turn through a gust and cross a wave crest. Watch the arrow's distance to the stern, the sail edge against the mast, and gull wingbeats against the sky. Repeat at a fractional cap such as 144 fps. Furl and reopen the sail, change the wind, dismount and reboard. Test a Hyoi Pear takeover and release.

### Known behavior: forward thrusts

A targeted forward stab can outlast a Bokoblin's or Moblin's damage
protection. If it connects early and the enemy is still in reach when
protection expires, the same thrust can hit again. The original HD
timing allows this too. Hybrid samples more points near the end of the
thrust. The frequency in play is unknown.

Keep the original attack window and protection duration. A valid new
contact after expiry can deal damage. Processing the same contact twice
or losing protection during hit stop is a bug. `fork_hit_clock.h` excludes
frozen updates from timer tracking. `d_a_bk_hybrid.h` keeps the timer's
starting phase across the first live update after a freeze.

Ordinary Bokoblin and Moblin hits still grant four original ticks of
protection. Extending this would also block unrelated contacts such as
arrows and thrown weapons. Darknuts share the timing helper but use their
own durations. Other enemies handle protection separately.

## Arrival and animation checks

- [Shutter arrivals](hybrid-arrivals.md) keep the entrance floor from sending Link back while control is returning. Check deliberate exit and re-entry.
- [Enemy lighting](hybrid-enemy-flash.md) preserves the first-step light for Bokoblins, Moblins, Keese and Miniblins through extra display frames.
- [Valoo](hybrid-valoo.md) keeps repeated body poses out of animation history on the summit and during the rope sequence. The tail retains its intermediate motion.

All three have offline regression tests. The reported scenes still need live confirmation.

### Dragon Roost Cavern

The player confirmed all four fixes in Hybrid. The offline tests use the dungeon's actor parameters and controlled engine inputs. Keep these scenarios for future playtests.

| Room | Change | Playtest |
| --- | --- | --- |
| Main shaft, room 2 | On the last rope cut, the cage used to read the geyser early while still hanging. It now accepts the command in actor order and retains physical rider updates through the drop. | Ride through the drop and first eruption. Watch for a missed lift or damage on the deck. |
| Magtail plates, rooms 12 and 16 | Magtail checks the floor at its feet then restores its center. Hybrid now compares the same height on consecutive pressure samples. | Leave a curled Magtail on the plate, lift it off and replace it. Verify the key gate and release. |
| Fairy pots, room 10 | An accepted bottle catch consumes the fairy even when body collision or escape becomes due. Earlier body contact can still heal Link. Catch range and swing timing are unchanged. | Try both pots with an empty bottle. Confirm one reward per fairy. Walk into one without swinging as a control. |
| Gohma, `M_DragB` | Gohma waits for the boss shutter script before requesting its intro. See [event ordering](boss-forest.md). | Enter with the stick centered. Check door closure, intro, camera release and immediate movement. Repeat after the intro has been seen. |

## Gameplay clock and contact coverage

### Interruptions

Count only active gameplay time through hit stop and menu pauses. On resume, finish the remaining motion once. A missed live turn or replacement invalidates the old motion. A confirmed defeat or phase change stays with its owner until the script can consume it once. A reset must cancel it.

Keep per-step registrations tied to the actual collision pass. Remember accepted hits across a frozen interval so a sustained overlap cannot repeat a block or a hit. Test a fresh swing and a new target separately. See [boss cases](hybrid-bosses.md) and [interruption checks](../../tests/hybrid_actor_validation.md#interruption-checks).

### Playtest checks

| Area | What to check in play |
|---|---|
| Pause and hit stop | Freeze a thrust near a pickup, open a menu, resume, then change rooms. Check the next movement, pickup count, sound and fade. A rejected scene request should have no visible effects. |
| Moving floors | Turn and aim while riding. The camera and a hookshot already in flight can step while Link waits on an unsupported carrier. Check lift departure, a brief touch and a bridge hang. Pull commands still need a matching Link update. |
| Swimming and sailing | Reverse mid-stroke, board while turning, circle a whirlpool and jump just as the boat lands. Check the normal sail with automatic wind both on and off. |
| Combat | Try the edges of a Darknut dodge, a turning Bokoblin shield and a last-instant sword reflection against Phantom Ganon. Check the ball’s movement and return on each step. The boss still chooses attacks on the original clock. |
| Arrows and drops | Fire through shallow water and into a shield. Check the first return movement and one splash or rebound. Collect an item by sword or boomerang across a pause or rate switch. |
| NPCs and puzzles | Follow Manny to a stop, walk Medli onto a moving deck, and crowd two walking ChuChus. Cross a blade trap briefly, land off-centre on a lava slab and cancel a pending event with a switch. |

These checks still need live confirmation. See the [offline cases](../../tests/hybrid_actor_validation.md#gameplay-clock-and-contact-boundaries).

## Two-step checks

These changes apply to Hybrid gameplay. A closing step finishes the original
interval. A display-only pass must never consume an input, hit or event.

| Area | What changed | Regression check |
| --- | --- | --- |
| Link | Late turns finish on the intended slope. Auto-jumps keep their original speed goal, including after a ceiling brush. Swimming can restart immediately unless Link should leave the water. | Turn uphill, jump under a low ceiling, release and press forward near shore. Check distance, height and exit priority. |
| Controls | Repeated reads share a tap and its menu mapping through a cap change. Cannon mouse movement uses the step duration before clamping. Fire creates the bomb immediately from that step’s muzzle. Ammo, sound and camera lock follow the same successful shot. Reload takes 60 active steps from either phase. | Press a remapped button while opening a menu. Switch between mouse and stick. Fire on either half, hold fire and try an empty bag. |
| Enemies | Moblin spear guards track both poses. A block by a Moblin or Bokoblin no longer discards an independent body hit. Elevated wall holds and Mothula protection count from the actual impact phase. Phantom Ganon's orb uses consistent steering geometry. | Block and strike from another source. Check same-swing protection, hit stop, release beside a wall and orb returns at the steering boundary. |
| Boarding | Ship tilt survives boss-warp resets. Terry's raft retains distance and path progress on stops and checks rider, hammer and weapon contacts at the live pose. Leaf lifts distinguish boarding from staying aboard. | Board, dismount, approach a moving shop, then hit it near the edge. Check stopping and restarting without rollback. |
| Entry | The Hyrule ship portal and one-shot cylinders retain brief crossings. Warp pots retain a valid first landing. Script orders, retries and deletion remain single transactions. | Cross and exit quickly, graze the boundary, change rooms and re-enter. Check held switches still require occupancy. |
| Light | Weather tests the clipped Mirror Shield or Medli beam against each moving particle halfway along its path. Only the remaining motion changes on a hit. Wind, fade and the regular collision check still run once. | Sweep past drifting poison, clip behind a wall and hold steady. Check one clearing interval. Room mirrors alone must not clear poison. |

The player cannonball starts at the muzzle. Each later simulation step
moves it and checks terrain and contact. Gravity starts after the original
eight frames of straight flight. Its clock starts at launch, so an opening
shot cannot gain a full frame of travel by the closing step. Legacy True
keeps its original launch gate. Enemy cannons keep their original cheap-effect projectile path.

The dispatch test counts 60 actor calls per simulated second for 13 relevant
profiles and 30 when each conversion is disabled. Actor fixtures separately
check the work inside those calls. Scripted event orders, leaf-lift wobble
and the weather update still run once per original interval. They consume
intermediate crossings, boarding or beam samples. Check them for missed or
duplicate responses, especially when a room or event changes between steps.

Run `tools/fork/hybrid-check.ps1` for the offline checks. Synthetic actors,
collision services and mapped inputs cannot establish live feel, scene
placement or hardware behavior. See the [game-side review register](../../decomp/docs/hybrid-review.md).

## Remaining original-rate work

These are implementation risks to resolve. None requires matching the old sampling grid as a validation rule.

- Test a cancelled event with a full queue because it can occupy its slot
  until selection. A delayed switch from a script still depends on that script.
- [Boss encounters](hybrid-bosses.md) separate movement, reactions and
  attack geometry from the 30 Hz choice of attacks and scripted events.
  A real miss on the first step rules out reconstructing another pose
  for that part. Check timing, interruptions and progression separately.
- Slow targets need a full sweep. Cutscenes and guard capture scripts
  share a queue. Keep script ordering and countdowns on their own clock
  so an extra strike cannot restart a capture. Test refusal and retry.
- Scripted rewards and hook-carried items have their own delivery rules.
  Check cancellation and a new boomerang crossing the same item.
- Eligible Link, Moblin, Bokoblin and Darknut movement can consume a tree or bush
  push on either step. Other bodies lack a matching displacement reader.
  Keep non-cut reactions and slot release together. Check overlapping
  trunks, a clip, a cut beside a body, full animation pools and repeated wind.
- Climbing requires a verified rigid wall or lip. Saved floor triangles also
  support tracked hook and arrow attachments. Deforming wall climbs,
  steep faces and unverified carriers retain the original
  timing. A single transform could slide Link off the grip. Check both
  carrier orders, a blocked lip, a different landing mesh and a new grab
  after release. A lost live mesh must never carry its former passenger.
- Balance wind and hit impulses still enter at the original boundary.
  Test a bomb and opposing riders in both orders for duplicate torque.
- Keep native separation for actual combat hits, held or scripted bodies,
  vertical corrections and pairs whose contribution cannot be identified.
  Guessing from total movement can charge the same push twice. Check a
  packed doorway, a hit versus a miss, opposite shoves, a weight change
  and a third actor leaving against a wall. Check each dependent pair.
- Crawl constraints and scripted knockback can reposition Link or disable
  wall checks. A second correction can push him through a wall. Event-driven
  NPC placement, rope attachments and externally pushed drops need their
  owner's transforms or displacement before their motion can be divided.
- `fork_deck*.h` updates eligible hulls, collision and the attached pirate
  door between script decisions. The stationary ship can release Link's
  hold. Demo placement and untracked riders can still require whole steps.
  Check boarding in both actor orders, turning across the angle wrap,
  entering the door, and a crane attachment during a path change.
  Bridges and active boss sand use saved vertices. See the [surface study](hfr-moving-surfaces.md).
- Walking NPCs still need a known command and stable ground. Check changing
  floors, a suppressed Ba1 move, Tc stool placement and a dialogue stop
  after a wall clip. Preserve any scripted placement.

### Precision follow-ups

The [actor test notes](../../tests/hybrid_actor_validation.md) track offline evidence and open integration checks. The lift acceleration, Octorok speed cap, Wind Crest and Darknut midpoint fixtures now pass. Playtest these on both phases with a near miss and a no-contact route.

- `d_a_player_main_03.cpp` (`procSideStep_init`, `procBackJump_init`), `d_a_player_hybrid.h` (`Flight::advance`) and `d_a_player_landline_t60.h` (`lkT60Land::begin`). The archived level route preserves all five vertical paths. The old apparent height deficit came from treating stored launch speed as the initial slope, ignoring that gravity applies before movement. Test slopes, ground snap and trigger delivery separately. A logged floor return only brackets contact.
- `d_a_player_hybrid.h` (`battleThreshold`). The speed tests anticipate whole gravity increments. Check both launch phases and a short external speed change. Moving an uninterrupted threshold earlier can shorten the arc.
- `f_ap_game.cpp` (`fapGm_Execute`) and `d_s_play_8.cpp` (`dScnPly_Draw`). Audit consumers of the shared frame counter and the vegetation list. A new midpoint producer needs a matching reader before the scene clears it.

### Runtime follow-ups

- `runtime/src/t60/t60_evlog.cpp` (`evlog_step`). Check a short event at each simulation phase. A frame-end-only timeline can miss both start and finish.
- `runtime/src/t60/t60_audio.h` (`ctl_runs`, `se_step_logic`). Check actual playback and rapid pickup sequences. The offline test stops at the audio engine's start request.
- `interp.cpp` (`hook_024FFC40`) and `framegen.cpp` (`camera_drawn`). TAA can read the restored simulation pose after camera draw. Compare reprojection with the drawn pose during a steady pan. This path is inactive with TAA off in Hybrid.
- `runtime/src/t60/t60_test_rng.cpp` (`t60_test_rng`). Treat keyed randomness as a diagnostic. Check actual eligibility, rate and side effects before calling different random histories a bug.
- `runtime/src/t60/t60_draw.cpp` and `runtime/src/fork/link_root.h`. Check that visual correction preserves a new contact when the passenger changes direction or releases a carrier halfway through a frame.

## Reproduce the checks

`pwsh -File tools/fork/hybrid-regressions.ps1` runs the focused [transition and contact tests](../../tests/hybrid_actor_validation.md#transition-and-contact-regressions) offline. The full suite includes them. Each `HYBRID_CHECK` line reports one behavior. A failure means at least one check disagreed with its reference. A missing result means the runner could not establish coverage. Both block acceptance. Run with `-Python` and `-Compiler` to override tool paths.

`pwsh -File tools/fork/hybrid-check.ps1` runs without the game. This covers
scheduler and input tests, actor-source timing checks, and isolated gameplay
functions with simulated engine services. Failed motion checks and incomplete
interaction probes both block acceptance. The runner lists them separately
after the remaining checks. A passing runtime test count covers only that subset.
`python -B tools/fork/hybrid_audit.py --list --decisions` lists actor sites and
searchable historical comment excerpts. The scheduler checks protect
simulation from display-only work. Changed original-rate guard patterns
request review. Source patterns alone cannot certify gameplay.

`hybrid_verify.py --baseline` runs the decomp [Hybrid comparator](../../decomp/tools/true60/HYBRID.md).
Without a spec, this requires preserved Link and camera state at shared times (`--uninterrupted`). A scenario verdict needs
`--hybrid-spec FILE` with predicted Link and camera midpoints and independently measured `hybrid-evidence.json` in
the Hybrid capture directory. The capture script does not provide those
scenario-specific measurements automatically. The old exact-dump
and state-word options belong to legacy comparisons. `--peer` checks two
Hybrid captures for complete simulation and camera coverage at different
caps. A change in simulation beyond logging precision blocks this check.
Cadence and trace integrity alone cannot establish that an attack or trigger worked.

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

For a second route add `-Hops` to both capture commands and replace
`--turn` with `--hops` for verification. Use open level ground. The
test checks all five launches, every half-step of vertical position and
speed, the airborne action and the first return to the floor. It sums the
velocity-first motion implied by `procSideStep_init` and `procBackJump_init`.
This measures vertical motion. Script delivery needs separate evidence.
Use `-Mode true60` and `-Mode true120` for legacy controls. The switch
script uses the request path behind the checkbox. It checks gameplay
steps and the camera timeline, leaving the actual UI for hands-on testing.

## Transition and contact fixes

The first December 17 tests missed changes of action, hits delivered after
the swing and extra draws between gameplay steps. The expanded
[regression checks](../../tests/hybrid_actor_validation.md#transition-and-contact-regressions)
reproduced 12 failures at decomp `5be8f4d6`. Keep both starting phases in coverage.

| Area | Hybrid handling | Playtest |
|---|---|---|
| Dodging | A fresh A press reaches the normal button handler on strafe entry. A late hop keeps the approach already travelled and spends only the remaining time on launch. | Tap A as lock-on movement begins. Alternate sides on level ground and a slope. |
| Sword | A thawing thrust accounts for the speed on either side of hit stop. Orca's teaching guard can receive the last active half of a swing before his next lesson update. | Thrust through hit stop. Check single lesson credit and rejected swings. |
| Arrows | Clip the shot at the surface and resolve earlier targets before committing a splash. Start a stone rebound on the next available movement step. | Shoot at a switch near water, then at stone. Check the first impact, splash and return. |
| Stalfos | The detached head classifies the attack that hit it. Upper-body recovery remembers a valid landing through the next ground check. | Follow a jump cut with a spin. Watch damage and the transition back to walking. |
| Rope lift | A due partial-cut hint advances before a fresh cut can replace its timer. | Space out cuts and check hint progression through the final break. |
| Sailing | Complete the launch turn for Swift Sail wind selection. Align steering recovery to the water contact. | Jump while turning across a wind sector. Keep turning through landing in both directions. |
| Vegetation | Ground placement and the visibility flags used by collision advance on gameplay steps. Additional pictures can still update the drawing matrices. | Cut grass and flowers as they appear while turning the camera at different frame caps. |

The [actor fixtures](../../tests/hybrid_actor_validation.md#ground-controls-and-sailing)
use controlled inputs and geometry. The camera checks exercise the view
producer and draw history separately. Live animation, input latency,
collision and the combined rider, hull and sea still need a playtest.

## Known limits of legacy checks on Windows

The separate upstream `compare60_test.py` wrapper tests require zsh. Two lock-on
fixtures split a Windows drive letter as a process suffix in `--target-gate`.
The event sound fixture needs the generated `wwhd_src/include/fn_names.h`
for caller identification. These pre-existing failures are reproducible at
decomp checkpoint `2093c01`. They do not determine Hybrid acceptance.

## Build observations before the policy change (2026-12-16)

These are historical measurements. Require the uninterrupted path at shared times. Investigate changed outcomes against the contact evidence described above.

The `--turn` check rejected the earlier 90, 120 and 144 fps traces despite
their continuous timestamps. Scripted input previously lacked a live
preview sample. Those recordings cannot establish live controller behavior.

### Earlier build only

Windows decomp fast build, Dragon Roost Cavern, ten seconds per route.
The worker was on and unchanged-draw replay was off.

| Check | Observed |
|---|---|
| Walk, turn and release | At caps of 60, 90, 100, 120, 144, 175 and 240, all 600 logged Link and camera samples matched across caps. These are internal updates and draw passes. Hidden runs cannot measure monitor delivery. |
| Original 30 Hz control | On the walking and hop routes, Link's procedure, position, velocity, angles and animation, plus the camera eye, centre and FOV, matched at every original frame boundary to log precision. |
| Four side hops and a backflip | All five landed on the same ticks as the control. The extra midpoint sampled the same side-hop arc about 0.3 game units closer to its peak. Only level ground was tested. |
| True 120 → Hybrid 120 → Hybrid 144 → True 120 → Hybrid 120 | Found a one-tick jump followed by three repeats returning to True 120. Preserving the recorded endpoint fixed it. The new check fails the original trace and passes the rebuilt one. |
| Offline | 61 selected runtime tests, the fork harnesses, 12 verifier tests and 16 source checks passed. Platform tests use isolated code and simulated contacts. |

**The legacy comparator flagged sound.** Steam vent starts (`0x612E`)
differ from 30 Hz in both Hybrid and existing True 120. Random state
already differed at the start of the route. Vent timers use random delays
and advance once per original frame. The hop comparison also flags the
unused second register of the single-argument targeting wrapper
(`025E1988`). Actual lock and release IDs `081C` and `081D` matched on
the same original ticks. Investigate sound eligibility, frequency and duplicate starts.
These traces alone establish no gameplay failure.

## Hands-on checks

For a manual comparison, use the same scene in True 120 and Hybrid capped
at 120. Check circle running, side hops uphill, ledges, turning and releasing
the camera, gyro aim and the baton. Board and leave a moving platform, wait
through a direction change, then switch modes while riding. Check the
relative positions of Link, the camera, nearby objects and the platform.

For the expanded contact checks, start with these cases.

- Pan at constant speed, then let go. Check for paired frames during shake and a reverse step on release. In `WWHD_FORK_MOTION_LOG`, match the drawn view (`C`) to the Hybrid sample (`R`) by pass. View 1 is orbit, 2 is aim and 0 has no matching observation. Zero applied weight means the angular preview did not contribute.
- Walk past a post with a pursuing Bokoblin. Check pursuit with a clear line of sight, then deliberately break it. Collect isolated rupees and a row of them. Listen for missing or repeated sounds and check the total.
- Repeat a launching attack on a standing guard on flat ground and beside a wall. Check travel, impact, bounce and recovery. Compare the same hit type since some attacks only stagger or knock the enemy down in place.
- Try single targeted forward thrusts from close range and at the tip. For a suspected repeat, check the enemy's health, protection expiry and renewed sword overlap. Two flashes alone do not establish two damage events.
- Block and take a Moblin thrust. Try a jail guard with a barrel, a Bokoblin's first swing, a Darknut kick and an electric ChuChu. Check for missed attacks, double damage or a repeated capture.
- Shoot a target just in front of a wall and one behind it. Walk over a rupee as the boomerang reaches it. Check for a single impact or reward.
- Climb straight up and sideways, including a moving wall if available. Cancel and retry near the lip. Watch for sliding or a second pull-up. Crowd two enemies into a corner, swing past one and back away. Check for a second shove or a stuck actor.
- Cut trees and bushes while brushing past them. Bend flowers and cut several plants together. Check one displacement, fall and reward per eligible interaction.
