# Gohma and Kalle Demos in Hybrid

A branch check executes extracted actor code with controlled inputs. A path check also compares motion against independent geometry or elapsed time. Neither establishes an integrated encounter pass.

## Gohma entry

`M_DragB` start 0 places Link outside the intro radius before `BS_SHUTTER_START` walks him through the door. Both orders resolve to priority 255. If Gohma queues first, the shutter can retry on the same update that ends the intro. Link can miss the idle update that clears his original demo mode in `setDemoData`. The door waits for Link's dash completion (flag 1115) before closing, so a stalled dash can leave the camera on the doorway.

Hybrid's `gohmaShutterPending` defers new requests during mode-6 player creation and start event 207. It checks the current distance again after completion or cancellation. Accepted intros still release normally. The floor-exit guard is separate. The queue race is reproducible offline. The precise cut in the reported freeze and whether it also occurs in stock remain unconfirmed.

## Implementation and evidence

Sources are under `decomp/wwhd_src/d/actor/d_a_*.cpp`. The shared actor header `include/d/actor/d_a_bmd_btd_hybrid.h` supplies interval anchors, protection clocks and the closing decision scope. Midpoints run before the whole-frame guard. Morph play and calc publish joint matrices and callback outputs. The controller and blend inputs retain their origin for native pre-play tests at close. Several steering and spring solvers also use their original inputs at close. External writes to those inputs between solves need tracing.

| Phase | Evidence | Remaining check |
| --- | --- | --- |
| Gohma tracking, jab, punches, three fire patterns | Branch checks in `btd::GohmaPose::start` at 3110–3199. Attack gates and interruption tested with pose and collision helpers substituted. | Trace actual eye, body, hand and nozzle matrices, fire growth/reset, first and last active samples and simultaneous part hits through `btd_damage`. |
| Splash flight, debris, detached head | Path checks for both gravity orders and splash termination in `btdExecSplashMove` at 1330. | `HeadFlight` at 3059 and debris use separate actor logic. Check steering, bounce and single landing effects. No independent reflection branch identified here. |
| Tail, peg, ceiling, boards | Path checks for fall and `dr2::RockFollow`, floor replacement, both hit phases and rope handoff. See below. | Test real tail callback to `kuiFollow` at 351, rope order, rock stagger matrices, board cylinder and rider continuity. |
| Flower flight, fall and petals | Path checks for acceleration, gravity onset, terrain clamp and residual bounce in `bmd_exec::FlowerMotion` at 603 and `bmd_move` at 337. | Test moving terrain and rider entry/exit against all six real BGs including `bmd` at 189. Verify corrections survive the closing solve. |
| Core damage and death | Branch checks for both hit phases, protection and water range in `core_damage_check` at 66. | Trace actual sway onset, loose core floor response and one lethal transition. |
| 20 hands and 8 feet | Branch checks for chain selection, cut, both foot attacks and underground pursuit in `handHalf` at 533 and `footHalf` at 285. | Compare successive joint positions, regrowth, simultaneous chain/eye hits and shove against moving Link. Fixtures substitute chain and model services. |

## Rock and board timing

- `d_a_dr2_hybrid.h::Fall::midpoint` publishes a strict crossing of joint 3. `btd::takeRock` at 3124 checks both process identities, the live source, fall state, position and speed. The first eligible BTD read runs native damage, interrupts the attack and starts animation 0x2A. If BTD already ran, its next read is before the closing action switch at 2703. The acknowledgement prevents `dr2_fall` from reissuing the hit. Ride, timer, shock and rock sound still commit at close. `rockPose` at 898 prevents blend restart. States 20 to 22 and shell break advance on decisions.
- `bita::mode_normal` at 75 consumes a fire result on either step and retires the cylinder immediately. The board remains solid during its native burn sequence. The midpoint stamp at 161 keeps `mode_dead` from spending the first RNG draw early. Demo deletion remains on decisions.
- `hybrid_boss_rock` exercises extracted readers in both actor orders, separation before close, pause, actor replacement, cancellation, changed trajectory, stale tokens and end mode. It checks one reaction start, shock and sound, the 100-tick stun command and a single crack with three particle calls at timer 40. Board controls cover wrong attack, missing source, demo, reuse, both hit phases, burn at 20, break at 88 and deletion at 90. Services and animation stop are controlled. Verify actual order, effects and interruption after acknowledgement in a combined trace.

## Kalle Demos ride timing

`d_a_bmd.cpp::ride_call_back` and `d_a_bmd_exec.cpp::flowerPhysical` use the active step from `fork_hit_clock.h` for the pull, hinge and background delay. Two paused raw steps used to break the pair. With the flower at x=0 and Link at x=500, the first pull reached 300. The next pull incorrectly spent another 400 and reached 0. The hinge lost its midpoint and stayed at −4000. A separate closed-flower contact counted down to 19 at the first close.

- `d_a_bmd_hybrid.h::Pull` spends up to 200 per half of a continuing catch. Multiple petals share the budget. The example ends at x=100. If the flower moves first, its 656-unit stroke reaches −4328 before the catch. If Link rides first, the catch stops the stroke at −4000. `Stroke::stop` retains only the matching angle and tilt. A missed live turn, replaced boss or cancelled catch must discard the saved stroke. A new rider gets a fresh pull.
- `flowerBgTimer` keeps the body and five petals disabled for 20 original ticks from a closed-flower ride. The first decrement is due after two active steps and expiry after 40, in either actor order. The callback publishes the start, closing step and process ID separately. Clearing and boarding again can restore the same value before the first decrement. The new contact owns its own interval. Scripted 30, 100 and 30000 counts keep their original closing updates. The landing token in `FlowerMotion::resume` still uses the raw step because `d_a_bmd_move.cpp::damage` reads it within the same execute.

`tests/hybrid_boss_flower.ps1` runs extracted callback, hinge, timer, mesh and capture code. The fixture calls the real `noteActorPause`, `finishStep` and `stamp` with controlled steps and a keyed latch substitute that erases mismatches. It checks both contact orders, menu and hit-stop freezes, skipped live turns, replacement, cancellation and re-entry. The integer and half-unit cases compare exactly. The fixture supplies contacts and substitutes the terrain solve, animation and matrix services. Verify live callback order, tilt, carry and one capture across two petals. Keep the capture decision on the original boss turn because a second decision can consume the catch and enter the eating demo early. Check the frame 20 gate, frame 23 protection and frame 27 effect around a pause.

## Validation boundary

Ran `tests/hybrid_forest_motion.ps1`, `tests/hybrid_boss_rock.ps1` and `tests/hybrid_boss_flower.ps1` with pinned Clang. Forest checks both syntax configurations, execute gates and independent discrete flight sums. Fixed dyadic samples compare exactly. No game run. Full generated builds and shared collision dispatch are outside these checks.

Actor-local arrays stay in their owning translation units. Flower landing and rider handoffs use existing guest-address latches across units. Check pause and re-entry in the fast build. `forest::calc` saves the full blend source for models beyond the original 128-joint limit. The fixture checks a 129-joint model and retained midpoint matrices. Verify direct Set contacts on both sides for sword, arrow, boomerang and body, including brief crossings, persistent overlap, cancellation and re-entry. Record first divergence, damage, protection expiry and downstream events separately.

Retain 30 Hz attack selection, RNG, command counters, phase commits, demos, spawns and rewards. Extra evaluations could shift attack windows or duplicate drops. Compare elapsed decision times, draws, active windows and one-shot counts through a full cycle and defeat. Trace each physical half against independent paths before accepting contact differences.
