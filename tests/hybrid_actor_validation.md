# Hybrid 60 actor fixtures

`hybrid_reference.h` subdivides uninterrupted stock motion using its update order and elapsed time. The ideal 1000 Hz reference preserves the same path. A changed outcome needs evidence of a real intervening interaction. Rates use elapsed simulation time. The deck runs at additional synthetic partitions to expose transform errors. Those partitions do not exercise the legacy game modes.

Fixture passes cover the named contracts. Projectile original and legacy scheduling, lift endpoint arithmetic, and whole-step bridge and sand checks are compatibility evidence. Source review flags and synthetic reproductions leave live behavior unresolved.

## Ground controls and sailing

- `hybrid_walk_input` follows normal speed and heading through foot movement. `hybrid_cut_input` exercises buffered presses, hit windows, combo expiry and travel. `hybrid_climb` covers wall entry and sustained push delays. Check actual animation and collision together on uneven ground.
- `hybrid_world_input` runs the game’s hold and toggle decisions, transition effects and wind smoothing. Actor availability, pad levels, audio sinks and wind commands are synthetic. `hybrid_follow` checks automatic camera motion, obstruction responses and publication of a checked view. `hybrid_orbit` verifies that the renderer keeps the matching view and rejects stale or mismatched marks.
- `hybrid_sailing` checks helm, speed, travel and launch. The wind ramp fixture runs `forkWindChase` and `procSteerMove` in both orders. Applying two independent chases previously gave 22.13 instead of 22.165 on the first interval. Require exact speed and distance at each boundary of this route. `hybrid_water` checks water levels, spring motion and contact. Verify peak and travel before first contact in both launch phases. Test the receiver independently with a brief crest and a near miss. Synthetic water and steering inputs leave combined wind, sea, ship and rider behavior open for playtesting.

## Camera, sight and sound

- `hybrid_orbit` runs the draw function against a known turn with moving centre. It checks the display angles, missing or mismatched input tags, shake, cuts, acquisition and release. It cannot measure monitor delivery or controller latency.
- `hybrid_enemies` checks moving sight lines against a post. The stale-eye controls include false cover and missed cover. Test both phases and reject samples from skipped calculations, other frames or replaced actors.
- `hybrid_knockback` supplies synthetic launch velocities and a flat floor to the actual damage movement and collision history helpers. Check both phases against the move-before-gravity arc through first impact. Include a newly raised floor and legacy mode controls. Attack selection, world geometry and post-impact animation need live checks.
- `hybrid_pickup_audio` uses the rewritten scene block, field pickup callback and both sound gates. Synthetic contacts include cancellation, re-entry, duplicate callbacks and a near miss. The sink counts sound requests without playing audio.

## Short-lived contacts

`hybrid_world.cpp` tests the registration list against the actual
`dScnPly_Draw` mass preparation condition. In temporary fixture variants,
matching producer and consumer schedules passed at both 30 and 60 Hz.
Advancing only the producer spent random draws on discarded work. Advancing
only the consumer left it with an empty list. Both failed. This tests list
delivery with active vegetation. Live damage and script handling need their
own observations.

## Hybrid changes checked offline

- **Lift and balance motion.** The 12 Hlift acceleration and braking cases follow the speed-first arc. The balance fixture covers load duration, repeated callbacks, opposing riders, carried stones, both execution orders and a sound threshold. Rotation and matrix services are synthetic.
- **Projectiles and drops.** Check clipped segments, continued and interrupted flight, terminal Octorok shots, attachment on a turning mesh, lost support, item eligibility, stale hits and duplicate claims. Inventory and live moving targets need separate evidence.
- **Midpoint eligibility.** The Wind Crest now receives a brief valid answer. A Darknut can use a valid brief crossing at the scheduled decision. Near misses, stale candidates, extra rolls and missing activations are checked separately. The timer fixture counts elapsed half-steps from either hit phase through protection, guard and stun expiry, including replacement and skipped dispatch.
- **Link and receivers.** Extracted branches cover blocked crawl, knockback, climbing and surfacing. `hybrid_collision_dispatch.h` exercises the production registration, hit clearing and attack dispatch with synthetic guest colliders, geometry and callbacks. It checks curved swings, impact vectors, overlapping attack shapes, rejected candidates, mixed receivers and stale contact. The combat harness tests phase, guard, recovery and cue counts. Verify real health, recoil and hit stop on both participants.
- **Arrow and pickup order.** `hybrid_collision_dispatch.h` tests the actual server dispatch with a simulated rounded end cap, targets before, at and beyond a wall, boomerang sight-only targeting and competing attacks in both orders. The actor fixtures separately test wall effects, reflection, moving attachment, canceled ownership, identity reuse and single reward delivery.
- **Combat and capture.** `hybrid_combat.cpp` covers Darknut attack types 0–5, both armor states, Bokoblin types 0–2, startup, interruption, cooldown expiry and charge transitions. `hybrid_capture.cpp` exercises the real jail callback at scene delta, timer snapshots, one rejected order then acceptance, alarm and transfer. The electric response fixture combines sword segments, body contact and guard. Enemy tables and engine services are synthetic.
- **Climbing.** `hybrid_climb.cpp` exercises wall motion, transfer to a moving lip, clearance, pull-up playback, cancellation and stamina. `hybrid_passengers.cpp` checks the server across compilation units, including held steps, wrapped yaw and slot reuse. Verify real wall geometry and the final return to ground carry in play.
- **Crowding.** `hybrid_body_contact.cpp` exercises the correction, rank and movement writers with synthetic bodies and weights. Check order, opposite pushes, blocked travel, missed swings, real impacts, state changes, interrupted writers and a dense group. Confirm actual registrations, callbacks, damage and performance in play.
- **Triggers and vegetation.** Test rejection, retry, cancellation and re-entry. `hybrid_plants`, `hybrid_vegetation` and `hybrid_body_contact` cover mass queries, plant response, Link and enemy displacement, two roots, clipping, cuts and slot reuse. Confirm a live push beside a cut and one reward.
- **NPCs and passengers.** The walker harness covers acceleration, late stops, private path cursors, Bm1's model correction and terrain. Mk, Uk and Roten use extracted steering branches with synthetic route and attention services. The passenger fixture checks rigid callbacks and rejects unsupported carriers. Check live boarding and moving floors separately.

### Additional Hybrid fixtures

`tools/fork/hybrid-check.ps1` runs the scripts below with extracted procedures, simulated services and synthetic geometry. See the [review register](../decomp/docs/hybrid-review.md#offline-fixes-awaiting-live-evidence) for live checks.

| Script under `tests/` | Offline coverage |
|---|---|
| `hybrid_keese.ps1` | Actor dispatch, ice initialization, wake travel, actual J3D frame controller, burn arcs, pursuit, reserves, floor and wall interruptions, recoil, path deletion and push handoff. |
| `hybrid_stalfos.ps1` | Patrol, moving joints, spin and wall sweeps, guard angles, unarmed reach, protection through hit stop and loss of the mace. Route hit metadata through `ChkAtTg` into both Stalfos and Link, then change the attack before consumption. |
| `hybrid_st_parts.ps1` | Launch, upper and lower parts, kick, last skull hit, relaunch, death, mace ownership and both break routes through moving patrol. |
| `hybrid_battle.ps1` | Five airborne procedures, launch phase, gravity changes, parries and loss of travel. Four injected faults must fail. The Link contact fixture checks ground delivery separately. |
| `hybrid_body_contact.ps1` | Cylinder and sphere combinations in both orders, vertical separation, masks, stale owners, shared status on seven bones and native push credit. A stationary Stalfos cannot pay part of Link’s displacement. |
| `hybrid_companions.ps1` | Steering and input handoff, radial wind, turning carriers, short landings, ceiling, bounce, propeller and control loss. |
| `hybrid_rope_lifts.ps1` | Both geyser orders, brief riders, final rope retirement, board and release during gusts, ice tilt and reversal. Blade and projectile tests check per-rope identity separately. |
| `hybrid_environment.ps1` | Real `fpcEx_Execute` admission and step duration for 22 profiles, including KANKYO, sea, tide, ship and camera. Test pause, hold and exclusion, plus the scene's second lock check separately. Run the detector and lamp through the gate. Check all four fade speeds, plate re-entry, slow riders, obstruction, two mirrors, harp, held shield, opposing rays and save effects. |

**Offline verification, 2026-12-17.** The first pass checked the original 17 profile execute addresses in the installed HD table against `functions.tsv`, `decomp_hooks.txt` and the generated runtime slots. Link enters through `hook_0240EBB0`, which calls the game body. Verified the installed Stalfos body has 26 joints. Compiled 30 translated units in both plain and fast configurations with placeholder data and checked the cross-unit references for spheres, input, gusts and light.

The controls and sailing pass compiled 17 game sources in both configurations. Checked the walk, lock and sail-wind symbols on both sides of each call. In the generated dev sources, verified the tide guard's constructor, the camera’s `checkedView` call and the walk, lock and wind handoffs. The Link, front-wall, follow and ride hooks call the game bodies. These checks establish wiring. Use live evidence to confirm which branches execute in a given scene.

Only the detector and lamp fixtures run from the scheduler into the actor. Other fixtures test admission and actor code separately. Stalfos tests require the collision server to deliver the hit and publish the next reaction. Synthetic terrain, poses and services leave live room geometry, visual results and event acceptance unverified.

**Offline verification, 2026-12-16.** All 58 modified game sources compiled to objects in both plain and fast configurations with placeholder assets. The optional host-storage diagnostic covered 56 sources. Existing in-place guest constructors in `d_a_swattack.cpp` and `d_wood.cpp` trigger it even outside these changes. Both passed normal compilation. No game was launched.

Two temporary mutations in the extracted collision server failed the expected assertions. Removing the arrow contact bound delivered an impact beyond the wall. Removing claim capture lost the sword claim. The capture test follows the isolated event countdown. The actual capture demo also sets the timer at entry, so verify its total duration in play.

## Diagnostics from the offline fixtures

| Fixture | Observation | Open check |
|---|---|---|
| Bait and falling rock free flight | The old +1.500 and −1.600 errors came from integrating raw gravity. From height 100 the first stock tick ends at 98 for bait launched at −2 and 30 for a rock launched at −66. Both match exactly. | The fixture runs `daEsa_Execute` and `daFallRock_Execute` with synthetic surfaces and a stand-in for `fopAcM_posMoveF`. Check thin surfaces and competing impacts with live collision data. |
| Link knockback | Unweighted free motion matches the stock path through ascent, descent and terminal speed. A simulated clip breaks the free arc. Ground contact zeroes speed and a line clip alone retains it. | The fixture supplies the move from `posMoveFromFootPos` to `hybridLink::Flight::advance` and the position helpers. Check sloped terrain and the second sweep in `lkT60Land::begin` for missed or spurious contacts. |
| NPC sea-coordinate walk | −0.675 units after 4 s, relative to unrounded motion, identical to the original float accumulation. | `fork_npc.h` `move` rounds at design-interval boundaries. Measure drift at other coordinates and verify action thresholds and animation over contacts in the real actor. |
| Leaf lift | Arrival effect after 2.100 s in the established descent fixture. | `d_a_leaflift.cpp` `daLlift_c::_execute` and `MoveDownLift` retain whole-step decisions. Check eligibility, ascent, live riders and re-entry after arrival. |
| Deck matrix negative controls | At the two-part partition, the stale matrix and global rewind each give 3.8079 units of translation error and 1.5474 units of rocking error. Across partitions of 1, 2, 3 and 4, the respective errors are 0, 3.8079, 5.0772, 5.7118 and 0, 1.5474, 2.0599, 2.3156. | The corrected fixture supplies the rider's matrix explicitly. Exercise live attachment and release in both rider and carrier orders. |
| Historical deck yaw | Fast/slow correction produced 64/64, 160/96, 234/106 and 304/112 short-angle units across those partitions. Selected deltas gave the ideal 64 throughout. Live yaw integration is unresolved. | `d_bg_s.cpp` `BgSystemHD::dBgS::Move`, `dBgS_MoveBGProc_RotY` and `MoveBgProc` need a live carrier/rider test through held and released steps. |
| Raft bomb callback | The legacy control requests four initializations for four callbacks. Hybrid tracks the deck and bomb lifetimes. The fixture checks repeated and alternating riders, invalid meshes and a new fuse. | `d_a_obj_ikada.cpp` `daObj_Ikada_c::_ride` needs contact delivery and script progression evidence across a short valid contact, duplicate observation and re-entry. |

The deck review flags retain these historical leads. Any source-pattern change requests review and carries no Hybrid verdict.

- `d_a_obj_pirateship.cpp` `pirateshipDoorSetPos`, `d_door_info.cpp` `dDoor_info_c::setPosAndAngle`, and `d_a_knob00.cpp` `daKnob00_c::execute`. Follow ship door placement through collision movement and its trigger.
- `true60.h` `kT60Converted` profiles `0x0039` and `0x0044`, and the `pirateshipMoveBGCreate` call site with `d_a_obj_pirateship.h` `FN_MOVE_BG_TYPICAL_ROT_Y`. Review which live carrier and rider paths use the rigid callback.
- `d_a_obj_ikada.cpp` `daObj_Ikada_c::createInit` and `daObj_Ikada_c::_execute` select a type-specific callback and call `ikadaApi_dBgW_Move`. `d_s_play_t60.h` `kT60WorldConverted` controls the world BG phase. Verify yaw and attachment across carrier execution orders.
- `d_a_npc_p1.cpp` `daNpc_P1_c::_execute`, `d_a_npc_sv.cpp` `daNpcSv_c::_execute`, and `d_a_item.cpp` `daItem_c::_daItem_execute` and its movement actions. Exercise the guard and `CrrPos` paths with each rider before and after carrier movement.

The passenger fixture counts delivery to an instrumented callback. It leaves the actor or script behind that callback unverified.

## Projectile and knockback motion

Measure time `t` in stock ticks with signed gravity `g`. Bait moves before gravity without a cap, so its displacement is `v*t + g*t*(t-1)/2`. Falling rocks, Octorok shots and Link apply gravity and clamp speed before moving, giving `v*t + g*t*(t+1)/2` before clamping. The reference adds each whole tick's clamped speed. For a remaining fraction `r`, it uses `v*r + (v_r-v)*(r+1)/2` with `v_r = max(cap, v+g*r)` from that tick's start. This keeps terminal travel linear. The chosen half-tick positions and speeds are exactly representable, so no drift allowance is needed.

The bait, falling rock and Link checks compare every half-tick. Negative controls reject raw-gravity heights and a straight midpoint between correct bait endpoints. The bait wall test uses distance directly, including contact exactly at the midpoint or endpoint. A changed outcome needs evidence of a more precise interaction on the preserved path.

`daOQ_Execute` clamps at −100. The level shot starts with zero gravity and `action_tama_shoot` sets gravity to −3 at timer expiry. The regular fixture checks the action, forward travel with `hybridProjectile::finish` and injected hit results. The cap fixture extracts the movement block and supplies a no-push move with no prior speed calculation. A separate offline check covered expiry and shrink. Live server retention, victim-side damage and script delivery still need evidence.

**Original synthetic Octorok cap failure, now covered.** In `d_a_oq_exec.cpp`, start `daOQ_Execute` at expiry with height 0, vertical speed −98 or −99, no push and no contact. Before the correction two half moves ended at −100.25 with speed −100. One stock move gives −100 for both. The unequal speed changes leave a residual in the two vertical corrections. Launch speeds −97 and −100 passed. The ordinary level shot shrank away before reaching this cap. The corrected path finishes free travel at −100 for both cases. Live reachability remains open.

Two mutations in generated projectile fixture code triggered the expected deletion assertion. Leaving a deferred request pending produced two deletions for one wall hit. Ignoring the line-hit result produced zero deletions for one valid contact.
