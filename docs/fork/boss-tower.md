# Gohdan and Helmaroc in Hybrid

Actor coverage only. No game run or complete encounter equivalence claim.
Paths below are in `decomp/wwhd_src/d/actor`. The midpoint precedes
`t60w::Guard`. Native attack choice, RNG, scripts, spawns, event bits and
rewards still belong to close. Test their counts and order on both phases,
especially simultaneous hand hits, mask four and a lethal crest hit.

| Phase | Live work | Outstanding checks |
| --- | --- | --- |
| Gohdan flight, slam, sweep, clap, clasp | `d_a_bst_move.cpp::bstFirst`, attack helpers, morph, terrain and native joint shapes in `daBst_Execute`. Both phases call the native damage reader. Eye priority, partner cancellation, recoil and Co separation apply to the actor. | Partial. Compare entry and exit frames against native commands, especially a partner changing action between samples. Test simultaneous terrain correction and recoil. `bstStepRecoil` starts half of a native impulse on either hit phase and completes its decay on the next step. |
| Beam and gust | `beam_move` and `kankyo_cont` advance the live projectile, with two beam terrain probes and the native impulse. No boss projectile reflection branch was found. | Check Link body versus wind cylinder, simultaneous parts, shield and expiry against the real server. Beam and tower gust retain combat tagging. |
| Mouth | `bstCatchBomb` reads native Co on both phases. State 4 pulls by 15 per axis per half. `daBomb_c::execute` bypasses PIC and TICK restore for normal thrown or released bombs while the head is active. Live movement, terrain, wall reflection and sphere Set precede close. | Check profile 0x126 executes, both queue orders, short Co crossings, carry cancellation, wind, landing and fuse 1 versus 2. Terminal hits and fuse expiry stay at close to prevent duplicate explosions. Held, captured and other bomb types keep their existing actor dispatch. |
| Helmaroc tower, arena and crest | `firstMovement`, `t_fly`, `t_lastattack`, `t_down`, morph, neck, tail, terrain and `col_set`. `damage_check` reads both phases. `bdkProgress` commits tower, mask and death outcomes at close. | Partial. Check takeoff frame 23, dive retarget, peck, slam, landing, changed animation and stop or deletion between damage and commit. The post-pose head displacement sets the next crest turn. `BdkCrest` applies half the capped turn and samples both oscillators before the intermediate joint and collision updates. Check the crest during the scripted mask break. |
| Detached pieces and arena | Mask, feather and debris movement and terrain, BG transforms and block cylinders run at intermediate samples. The mixed-rider guard applies to transforms. `fork_surface.h::Step` permits support removal on either step even with a slower rider. Test both rider orders during collapse. | Grounded masks and slow feathers now receive base velocity on either sample. Fast feathers start blow cooldown with spin randomized at close. Block break and fragment drop remain closing decisions. Pending shapes skip midpoint resubmission. Test short hits, repeated contacts, wall clipping, bounce threshold, fragment retirement and rider support. |

## Helmaroc hit delivery

In `d_a_bdk_exe.cpp`, a hammer or lethal crest hit could take effect and
then lose its script transition. Skipping the close left the next midpoint
free to erase the result. A missed live pair also invalidated the pose
sample that previously gated delivery. Both failures reproduced offline.

`BdkCommit` keeps one accepted outcome for the encounter's single boss.
Damage, Link's hammer feedback and protection start at contact. The first
closing action allowed to process damage consumes the outcome once, even
after hit stop, an omitted live turn or a return to a full step. Checking
the address, process ID, tower phase, mask stage and lethal state prevents
delivery after replacement or reset. The start, knockdown, pending mask
demo, end and post-fight actions reject a repeated transition. The mask
demo still owns the change from stage 3 to 4 on event acceptance.

The closing action owns script order, the event bit and the demo or death
request. Replaying them can restart the scene or spend another mask stage.
Both halves suppress outgoing jaw and foot attacks while delivery waits.
A lethal hit also stops the old attack action immediately. Already launched
gusts keep their own lifetime. `bdkPose` still tracks joint history. Only
a midpoint that actually played the animation earns a half-length close.
`BdkTimer` counts one damage, shake or crest tick per two active steps
from impact using `fork60::hit_clock::stamp()`. A freeze contributes zero.
The peck release counter stays on the closing action so `kuti_attack` can
observe its exact value of 1. Test that release after a sixth hit during
hit stop and check one mask scene after a rejected event and retry in play.

`include/d/actor/d_a_tower_hybrid.h` keeps per-unit host state. Each
history has a single owning translation unit. Only the runtime latch conveys
head activity to bomb code. Motion reconciles unchanged components against
one native command, retaining corrected axes. Changed targets, simultaneous
terrain and damage, particle RNG, and player-side replay need integrated
traces. No numerical drift allowance is established for whole encounters.

## Offline checks

Run `tests/hybrid_tower_actors.ps1` for extracted actor branches against
controlled services and offline `gen.Glue.transform` plus clang syntax on
14 units. The fixture checks independent flight, limited turn, drag and
gravity calculations, tower fall, recoil, facing, hand order, cooldowns,
mask and crest hits, incoming bombs, reflection and capture gates.
It also checks the full closing-hit recoil train on a fixed axis, both
phases of detached mask and feather responses, yaw snapshots, RNG counts,
feather cooldown expiry and stale actor or slot rejection. The new
`maskContact` and `featherContact` readers consume the hit once. A midpoint
response uses the native fixed terms immediately. The matching close
samples the random terms before the next movement, using saved values
instead of a retained hit pointer. Check native collision ordering and
RNG sequence in a crowded fight, especially cancellation after a wall hit.
`hybrid_boss_flower.ps1` covers beam and gust samples.
`hybrid_collapsing.ps1` covers stairs and dispatch counts. These tests
do not execute the scheduler, real collision server or joint assets.

The Helmaroc checks run `daBdk_Execute` through closing body setup, including
the real `damage_check`, timers, `bdkProgress` and `col_set`. They supply
hit flags, attack type and unit damage, simulate the closing movement
and animation services, and use controlled joint transforms. The three
`helmaroc-*` groups cover brief and repeated contact, a frozen close,
two frozen steps, actual missing live turns, stopped movement, replacement,
cancellation, re-entry and attack suppression. For 3, 6, 12, 20 and 30
ticks of protection, check both starting phases, reject another hit one
half-step early and allow it at expiry. These checks reach the request
for each transition. Event acceptance, camera playback, real attack
geometry and rewards still need encounter evidence.
