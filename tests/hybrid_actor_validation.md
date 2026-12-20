# Hybrid 60 actor fixtures

`hybrid_reference.h` subdivides uninterrupted stock motion using its update order and elapsed time. The ideal 1000 Hz reference preserves the same path. A changed outcome needs evidence of a real intervening interaction. Rates use elapsed simulation time. The deck runs at additional synthetic partitions to expose transform errors. Those partitions do not exercise the legacy game modes.

Fixture passes cover the named contracts. Projectile original and legacy scheduling, lift endpoint arithmetic, and whole-step bridge and sand checks are compatibility evidence. Source review flags and synthetic reproductions leave live behavior unresolved.

A fixture using `hybrid_checks.h` fails on an empty report or more than 32 groups. Overflow names the first unrecorded group. Check the process exit status even when every printed group passed.

For [bosses](../docs/fork/hybrid-bosses.md), run `tools/fork/hybrid-check.ps1`. The `hybrid_boss_*` fixtures cover specific interactions. The forest, tower, sand, king, mini, wizard, Darknut, skull and phantom fixtures exercise movement and reactions. Check the active and interrupted path, both phases of protection and one decision per pair. Compare midpoint and endpoint against independent geometry or integration. Test both directions of a hit, including the effect on the next action.

`hybrid_actor_gate.h` checks scheduler dispatch. A dispatched profile can still skip movement inside its execute function. The actor fixtures must establish which branches execute. `hybrid_boss_contacts.h` runs the real server with controlled geometry, including part replacement, veto, an ending swing, hammer, a curved miss and a projectile stopped by terrain. The trap fixture tests native cylinder and shield paths. None of these isolated checks demonstrates an entire fight.

## Two-step regressions

Run `tools/fork/hybrid-check.ps1`. In addition to shared-time references,
exercise an input or contact that starts on the closing step and must
survive into the next opening step.

| Fixture | Required observation |
| --- | --- |
| `hybrid_walk_input`, `hybrid_link_contacts` | Preserve the continued turn and toe displacement, ordinary launch acceleration, cap and height. Accept a fresh swim restart while respecting boarding and terrain. |
| `hybrid_buttons_test`, `hybrid_clock_test`, `hybrid_cannon_test`, `hybrid_sailing` | One transition per controller poll across repeat reads, context switches and cap changes. Normalize mouse velocity before clamping. Require same-step spawn, launch heading, sound, lock and ammo. Check reload just before and at expiry, empty ammunition and cancellation. |
| `hybrid_enemies`, `hybrid_knockback` | Guard and body hits with equal and different attacker IDs, spear edges, reused actor slots and wall release from both phases. Same ID alone cannot distinguish two adjacent attacks with no separation. |
| `hybrid_mini_combat`, `hybrid_phantom_physics` | Measure protection from damage through freezes. Check orb movement against independent steering geometry while the hit gate remains closed. |
| `hybrid_water`, `hybrid_decks`, `hybrid_surfaces` | Compare ship tilt through boss-warp resets, retain partial path travel on an ordinary stop or impact, test a held rider and cross the leaf lift distance boundary in both orders. |
| `hybrid_puzzles` | Check real event orders, refusal, retry, stale owner, tangency, narrow entry, held occupancy and warp mesh replacement. |
| `hybrid_gohma_intro`, `hybrid_puzzles` | Start at the entrance before player initialization. Race both equal-priority orders. Reproduce the unguarded retry at camera release and test the guarded sequence, cancellation, accepted intro and rematch. The actual scripted dash still needs play verification. |
| `hybrid_magtail` | Run the lowered ground check and restored center through both light plate layouts. Test both actor orders, removal, bounce, re-entry and a heavy plate. |
| `hybrid_fairy` | Follow the animation window through catch approval, competing collision, final normal turn and escape. Check rejection, prior contact and a switch to one step. Use the fairy's original catch limits and body size with `cM3d_Cross_CylCylDepth`. Link's pose and relative motion are controlled. |
| `hybrid_pickup_audio`, `hybrid_environment` | A poison-only scene probes held shields before collision. Run the clipped beam through the particle query and weather countdown. The fixture replaces the native capsule intersection with known axis geometry. Reject stale, disabled and prematurely decremented cases. |

## Door and presentation regressions

These fixtures run under `tools/fork/hybrid-check.ps1`. Each can also run directly from `tests/`.

- [hybrid_arrival.ps1](hybrid_arrival.ps1) runs the original player start selection and floor-exit branch with controlled event, geometry and transfer services. Both Dragon Roost entries must survive a delayed handoff and allow a fresh return. Removing the handoff must expose a premature transfer.
- [hybrid_enemy_flash.ps1](hybrid_enemy_flash.ps1) checks that idle and moving enemies retain the latest light through the next picture. A draw-only change still rolls back. Check hit feedback separately.
- [hybrid_valoo.ps1](hybrid_valoo.ps1) drives synthetic joint motion through the actor and runtime submission paths at six display rates. Check both bodies, a separately moving tail, play counts, address reuse and a deliberately stale midpoint.

The fixtures cannot show which event fired in a particular save or what the GPU presented. See the [playtest notes](../docs/fork/hybrid-60.md#arrival-and-animation-checks).

## Gameplay clock and contact boundaries

- `hybrid_cut_input` extracts the scene reservation before the early return, the real timer, actor pause branch and step completion. Exercise live pairs through hit stop and separately force a missing reservation. Count sound, motion, attack time and freeze duration. Several paused actors must cost only one frozen step. `hybrid_environment` also checks initialized and incomplete scenes, alternate modes and camera versus held rider dispatch.
- `hybrid_puzzles` follows the blade trap through patrol, chase, obstruction and recoil. `hybrid_trap_damage` follows a separate controlled crossing through the collision server and Link's response. Check protection and the first eligible re-entry on each phase.
- `hybrid_bridge` and `hybrid_lilypad` exercise the actor updates with synthetic geometry. `hybrid_deform` checks independent rider histories through the background server. `hybrid_collapsing` tests switch edges, loss of support and registration failures. The older whole-step fixture alone cannot show midpoint motion.
- `hybrid_bridge` verifies the actual rope submissions. `hybrid_blade` and `hybrid_projectile_flight` check that the collision readers use those exact cylinder addresses. An unregistered rope keeps its full sweep. Independently cuttable sides cannot consume one another’s hits.
- `hybrid_passengers` checks the damage-reaction and carried-object readers, lift identity, brief contact, stale ground and a live bridge. `hybrid_clock_test` requests 64 riders with duplicates and checks release and reset. `hybrid_pickup_audio` tests rejected stage requests before acceptance.
- `hybrid_walk_input` covers stroke reversal, held boarding input and thaw. `hybrid_link_contacts` covers dive entry. `hybrid_water` checks the whirlpool endpoint and both orders of landing and relaunch. The ship owns ride history across isolated game units. Check the exported reader before relying on a single-unit fixture.
- `hybrid_enemies` and `hybrid_blade` check the end of dodge protection, delayed shield poses and sword contact with an incoming ball. `hybrid_projectile_flight` and `hybrid_boko_drops` exercise narrow water, blocked shots, paused contacts and pickup handoff. Include a live skipped step and actor reuse to reject stale responses.
- `hybrid_npc_walk`, `hybrid_companions` and `hybrid_body_contact` exercise terminal path nodes, boarding after a floor snap and closing separation. `hybrid_puzzles` checks tag cancellation, brief slab landings and blade crossings in both execution orders.

## Interruption checks

Earlier tests could advance clocks together, exercise only adjacent updates or replace the ice routine. They missed lost decisions, a second contact without extra damage and paused movement spending a second full step. Run the full suite for encounter coverage.

`hybrid_interruptions.ps1` drives the production pause clock and pairing helpers against an independent count of live turns. It combines hit stop, menu reports, overlapping pauses and render visits. Two negative controls deliberately age a freeze or defeat the replacement test. Both must fail in the expected group.

`hybrid_boss_contacts.h` exercises the collision server after a previous pause and across a pause between samples. Mixing raw and active step numbers used to lose finishing sword hits. Check that a boss arm cannot deal the same damage twice and that arrows and boomerangs resume at their midpoint. A moving part behind the projectile must miss. Keep the veto, cancellation, live omission and process replacement controls.

The actor fixtures cover the consequences. `hybrid_tower_actors` skips a closing turn after an accepted hit. `hybrid_boss_flower` varies the rider order, cancellation and replacement. `hybrid_sand_physics` permutes the parent and two Poes at reformation. `hybrid_wizard` runs the shared ice service and counts external calls. `hybrid_stalfos` and `hybrid_st_parts` check guard and spin delivery through a pause. Engine services and geometry remain controlled.

## Transition and contact regressions

Run `pwsh -File tools/fork/hybrid-regressions.ps1` from the parent repo. It rebuilds the affected offline fixtures. The full `hybrid-check.ps1` includes this run. Both require the decomp checkout. Neither starts the game. Run only one copy of each fixture at a time because the compiler replaces its executable in a shared build directory.

The table includes the original gaps from parent `9ba43698`, decomp `5be8f4d6`, and later interruption cases. Each row names a test that requires correct behavior even while the bug is open. Failure counts include repeated samples after the first divergence. They do not measure gameplay frequency.

| Check | What the previous fixture missed | Required evidence |
|---|---|---|
| `pause-clock` | A paused turn could age active time. | Check each source, duplicate reports, overlap and a live omission. |
| `actor-resume` | Pairing only consecutive raw steps discarded unfinished motion. | Exercise seven owners including Link. Reject a missed live step and replacement at the same address. |
| `pause-duration` | A late Bokoblin hit lost half a step of cooldown across a pause. | Compare both starting phases and every active turn for Bokoblin, Phantom and Ganondorf timers. Reject a stale Bokoblin phase. |
| `paused-flight` | A detached bone moved too far after a freeze. | Check midpoint, endpoint, speed and subsequent active flight against the original arc. Reject reused and stale history. |
| `hop-launch` | Installing an airborne procedure skipped the side-hop initializer. | Start moving under lock-on, then dodge either way on either half. Keep the ground travel already spent. Check launch, XYZ and speed against the gravity-before-movement arc. |
| `dodge-input` | The held movement entry covered sword input only. | Tap or hold A while entering a strafe. Check a single eligible dodge and no delayed duplicate. Include disabled input, other prompts and an already-held button. |
| `thrust-thaw` | The old fixture assumed an uninterrupted pair and missed the single-step handoff. | Request hit stop in either half. Check elapsed attack time, travel, speed and sound through pause, thaw and return to split play. Compare with an uninterrupted thrust. |
| `sword-handoff` | The slower receiver always had an active closing sweep. | Follow the last active half through blade registration, collision, Orca's guard and lesson progress. Include a miss and reject duplicate credit. |
| `arrow-water` | Expecting zero registrations on water entry hid earlier hits. The switch fixture supplied its own hit. | Clip at the water surface. Check a joint and an arrow switch before entry, a wrong switch type, a miss, a dry path and targets beyond the surface. Check both hit delivery and the resulting impact or splash. |
| `arrow-rebound` | Only a first-half stone hit exercised the return path. | Strike on either side of the half-step boundary. Check the stopped position, first return sweep, velocity, spin and single effect through subsequent travel. |
| `head-damage` | A fixed health subtraction bypassed attack classification on detached Stalfos heads. | A landed jump cut retains its own damage if Link starts a spin before the read. Check a miss, protection and a separate spin contact. Skip the reader on the first vulnerable hit. Reject retirement, a different attacker and an intervening skull decision. |
| `upper-landing` | The simulated floor counted equality as penetration. | Use the game's strict ground check, derive first contact from the move-before-gravity arc and follow the Stalfos upper body through landing and recovery. |
| `rope-hint` | Rope damage and retirement never exercised a replacement cut at timer expiry. | Cut before, at and after expiry. Check register `0xA507`, the type-6 hint decision and request count. Include weak hits, saturation and the final break. |
| `rope-release`, `rope-support`, `rope-lava`, `rope-damage` | The last cut could swallow a later flame command and leave a whole-frame rider hold. | Check the first command, gravity, mesh, carried center and Link's lava decision for both cut phases and both actor orders. Include unsupported contact below the magma plane. Actual deck edges and the live eruption phase remain unverified. |
| `cannon-fire`, `cannon-aim`, `cannon-gate` | An opening press waited for closing and could use a later heading. | Count spawns on each call and measure reload from the input edge. Check hull steering and free aim separately. |
| `hybrid_tower_actors` player cannon | A closing update could advance a freshly spawned bomb by a whole frame. | Compare both phases to elapsed-time flight and gravity onset. Check wind decay, fresh gusts, the disabled timed fuse, land and water blast registration, and duplicate visits. Movement and collision services are controlled. |
| `swift-wind` | The Swift Sail setter did nothing in the fixture. | Turn across a wind-sector boundary in either direction and jump on either half. Check the saved heading and the next weather update. Include no jump, no crossing and ordinary sail. |
| `landing-turn` | Countdown and steering were tested separately. | Land on flat water in either half. Follow recovery through expiry with both turn directions and a straight course. Check speed, heading and XZ against native steering order. |
| `flower-draw`, `grass-draw` | Tests bypassed pending ground placement or checked only particle timers. | Use real packet setup, update and cut paths with 17 flowers or 31 grass blades. Add zero to three pictures between physical samples, including an intervening camera that culls the plants. Check ground queries, height, eligibility, a brief crossing, a miss and single drops. |

**First offline results, December 17.** All 12 cases reproduced across 13 checks. The fixtures run gameplay code with controlled input, collision geometry, poses and engine services. The results establish reachable failures within those scenarios. They leave live placement and encounter frequency open.

- A dodge on the second half could lose the A press. When launched, a hop could erase forward travel and spend a full step on its first half. A thrust resumed short after hit stop.
- Orca missed a final active sweep ending on the first half. An arrow lost a valid switch hit before entering water. A stone rebound could spend a full original tick stationary.
- A Stalfos head took four damage for a two-damage jump cut when Link started a spin before the read. The upper body could recover one original tick late. A second rope cut at expiry could suppress the pending hint.
- A jump saved the wrong Swift Sail wind sector. Turning through landing recovery changed heading and travel. One extra picture changed a missed cut into a drop for both grass and flowers.

The runtime climbing check also required a hold on verified wall entry after that restriction had been lifted. It now checks both entry procedures, loss of verification and recovery. Unverified entry still requires a hold.

**After the fixes, December 17.** The full offline suite passed all 13 groups and 61 selected runtime tests. Additional probes cover backflip and roll entry, a submerged moving wall, rising and receding water, a reused lift slot, pitched travel after landing and wind changes in both actor orders. Orca's test exercises his teaching guard. Other slow receivers need their own proof of delivery if an attack ends between polls. The [playtest routes](../docs/fork/hybrid-60.md#transition-and-contact-fixes) cover integration with live actors and terrain.

**When extending coverage**

- Start before the decision under test. Exercise both entry phases, including a transition back from full steps where relevant. Keep an independent elapsed-time or geometry reference and at least one control that would expose a bad fixture.
- Follow both sides through the next consumer and the first opportunity for a duplicate. Record the first divergence. Keep effects, timers and subsequent movement under test after contact.
- Use real gameplay branches for the decision and the response. State which inputs, poses, terrain, audio or save services are simulated. A deterministic offline reproduction leaves real placement, frequency and interaction with other actors open.
- Register each new regression ID with its fixture in `tools/fork/hybrid-regressions.ps1`. Call `hybridCheck` on the actual observations and return `hybridResults()` after independent cases. Keep setup and extraction failures fatal. A missing, duplicate, malformed or failed result cannot pass. Retain the failing example after correcting gameplay.

## Ground controls and sailing

- `hybrid_environment` dispatches the ship and wind arrow through the process gate. It runs the arrow execute, material playback and frame controller at changing wind power on both phases. Check exact half-step advances, looping, zero wind and legacy exclusion.
- `hybrid_valoo` also drives the ship-relative arrow transform and runtime pose history at 60, 90, 120, 144, 175 and 240 fps. Check steering, vertical motion, independent wind direction and a visibility gap. Restoring the anchor cache alone failed 237/303 synthetic positions. The current maximum error is 0.00001018 units, below one float spacing at 192. For the shared actor checks see [animation timing](../docs/fork/hybrid-valoo.md).
- `hybrid_sail_motion` runs the grid execute, deformation, normal builders and smoothing helpers with a synthetic rest mesh. Compare the full mesh, both faces, clocks and gains to stock at shared times. Independently check a corner's ripple and shading at half time, the amplitude lag in crosswind, and one-shot commands arriving on either step. Exercise furling, freeze, gaps and process replacement. Removing the lag failed all 41 crosswind cases.
- `hybrid_sail_cloth` drives distinct midpoint poses through the draw and upload at 60, 90, 100, 120, 144, 175 and 240 fps. Restoring frame-end blending failed 290 of 371 position samples. Check normalized lighting, opposite normals, mast motion, cuts, GPU buffer selection and restoration, reappearance, actor reuse, disabled history and switching modes on a pending pair. GPU submission uses test doubles.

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
