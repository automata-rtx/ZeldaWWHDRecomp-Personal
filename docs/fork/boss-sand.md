# Molgera and Jalhalla in Hybrid

Branch checks exercise individual actions with synthetic contacts and terrain. Path reviews identify code that still needs direct coverage.

| Phase | Coverage | Evidence and boundaries |
| --- | --- | --- |
| Molgera flight, rise, bite, tongue and trail | Path review | `d_a_bwd_execute.cpp:457–625`, `d_a_bwd.cpp:224`, `d_a_bwd_move.cpp::eat_attack`. The first turn advances the head, chain, delayed segment transforms and native shapes. Check moving targets, emergence, bite entry, crossings, release and ring wrap against timed geometry. |
| Tongue hits and larva response | Branch check | `molgeraHit` and `d_a_bwds_exec.cpp:644–790` read eligible contacts before motion on both turns. The closing pose still handles attention, target masks and defense sounds. Test the last pull through `sita_hit`, third strike, fourth round and hook cancellation in the full action. |
| Larva travel and sand | Path review | `larvaHalf` handles pursuit, jump, entry, bounce and fail. Check changing terrain, a simultaneous knockback and landing, hook placement and deletion. Historical sand helper checks alone cannot establish these paths. |
| Jalhalla body, lamp, curse, fire and throws | Branch check | `d_a_bpw.cpp::bpwResponse`, `bpwHalf`, `bpwHalfJet`. Arrow stop, hammer recoil, curse flag and fire stop have branch checks. Verify moving lantern aim, damage-wall triangle, return and simultaneous wall/player hit. |
| Reflected light | Branch check | `fork_beam_server.h::sample` crosses the registered sphere directly. `jalhalla::exposure` and `bpwLightTurn` consume one observation from the previous Move. Multiple rays pay once. From alpha 200, sample 110 triggers `bpwSolid` on either turn, disables At and starts a 36-turn wait. |
| Split Poes | Branch check | `d_a_pw.cpp::splitPoeHit`, `Big_pow_down_check`, `d_a_bpw.cpp::daBPW_Execute` and `action_bunri_dousa`. Type 3 flight, landing, steering, damage and the last eligible collision pass. Check real collision order, wind, thaw and the final camera target in play. |
| Hookshot and external actors | Path review | `d_a_hookshot.cpp:568–777` segments the shot during an encounter. Verify profile 0xA9 against tongue and larva, especially a nearer target and sticking wall on one segment. ATT-101 supplies the tongue target in `d_a_att.cpp`. |

## Last split Poe

The collision pass follows actor execution. A contact while Jalhalla is in separation state `0x6f` with timer 4 counts even when its reader runs on the closing turn that decrements 4 to 3. A contact made after that decrement is too late. The old reader could see 3, or the parent could start reformation and raise surviving Poes' health before the second death reached it.

`d_a_pw_hybrid.h::resolvePoes` reads pending cylinders in child creation order when the first hit is read or before the parent counts down. This gives simultaneous lethal hits a stable camera target. Each hit goes through the native Poe damage reader. Only the child taking the parent from one health to zero sets `mKilledJalhalla`. The parent still decides once at close, checking defeat before the phase thresholds of 10, 5 and 0 and the original timeout. Running that decision per hit could start gathering before the remaining deaths.

The two actors can compile in separate units. Runtime latches associate the cylinder submission with both process IDs and the preceding active step. A separate read stamp keeps the child's closing movement from rewinding a hit already handled by another actor. A global pause preserves the contact. A missed active submission, replacement or freeze cannot carry an old slot into a new attack.

### Landing, hit effects and reformation

* On landing, `action_dousa` can advance mode 111 to 112 or 90 before the closing damage check. `submitPoe` clears any unread contact from the airborne cylinder before recording the new eligibility. The first collision after landing can still hit.
* `ClrTgHit` also ages the hit-mark counter on closing turns. `clearPoeHit` restores that counter after clearing the native hit fields. The collision pass owns the one closing decrement for a registered target. An extra decrement could allow an early spark or sound. Health damage has its own checks.
* The split roster retains its original slots. In `action_bunri_dousa`, state `0x70` raises every surviving child's health to 20. State `0x72` sets each survivor's status bit `0x4000` once parent scale exceeds 0.9. Both use `eachSurvivor` across all 15 IDs, checking process, type, parent and death credit. `Big_pow_gattai_check` excludes lethal recoil from the merge. The parent still waits for the surviving count or its timeout. The defeat camera separately scans up to maximum health for the credited child.

The physics fixture runs the landing transition and closing fallback, then injects a fresh hit. It uses the production target clear and counter gate with a simulated collision pass, covering accepted and stale hits for five closing ticks and through expiry. Reformation checks include a death in slot zero, survivors in slots 1 and 14, two separated survivors finishing in reverse order, invalid owners, and original-mode controls. Animation completion, lookup, deletion and demo acceptance are simulated. In play, check the first hittable landing, repeated hit effects, a late-slot survivor joining the body and a single gather after the last merge.

`hybrid_sand_physics.ps1` exercises all six orders of the parent and two children, both contact phases, a paused interval, both sides of expiry, simultaneous and staggered deaths, nonlethal damage, light arrows, ice, stale slots and reuse. The fixture runs the production countdown and separation branches through selection of defeat (`0x78`) or the reformation request (`0x71`). It supplies hit slots, actor lookups and ordinary one-point damage. The two actors also receive separate syntax checks with fast-build flags. Generated linkage, collision production, the full ice action, trial warp and camera demo still need integration coverage. Check a final pair of hits through hit stop, a refused demo followed by acceptance and a single reward.

## Jalhalla's skulls

`d_a_bpw.cpp::search_get_skull` sets the pull or throw command once. Existing Bubble actors carry it out. The body publishes the encounter through a runtime latch. In `d_a_bl.cpp::daBL_Execute`, loose skulls in states 100 and 102 integrate speed, gravity, animation, collision and terrain on both steps. Keep the original delay of the pre-movement sphere by retaining the checked position from each half. Held, frozen and disappearing skulls use their own action handlers.

`tests/hybrid_skull.ps1` checks the actor entry, ballistic positions through the fall-speed cap, a floor interruption and contact consumption. The floor, animation and matrix services are synthetic. Check actual throw direction, moving walls, a pickup between steps, simultaneous reflected light and a single drop on destruction.

## Remaining timing boundaries

* Actions, RNG launches (PW 110, BPW 0x14), spawns, rewards, demos and reformation stay on the decision tick. Check first travel after launch, last active hit and one spawn per transition. Frozen PW uses the shared ice path. Verify thaw and re-entry.
* A dark turn resets alpha to 200 and discards fractional credit. Re-entry before the closing action starts a fresh count without replaying setup. A dark close runs native recovery. Attack choice, initial stun setup and curse child creation remain on close. Check simultaneous curse and illumination, arrow priority and hit stop with live actor order.
* Link consumes each force once (`d_a_player_main_03.cpp:5363`). Check both halves of sand and wind through hit stop, heavy boots and cancellation. Co resolution, shared collision dispatch and scheduler require parent integration tests.
* `d_a_bwd_bpw_step.h` pairs by process and step. Closing filters reuse unchanged operands. Check external correction, actor reuse, lost turns and animation changes. Cross-unit encounter and crossing stamps use runtime latches. Pair storage is local to each execute path. Verify transformed builds, including the existing `GOUEN_FIRE_HIT` binding at 0x10192534.

## Offline checks

`hybrid_boss_light.ps1` exercises actual beam geometry, the physical reader, closing setup and timer loop. It checks both threshold phases, one freeze sound and animation, interruptions, duplicate rays, process reuse, hit stop and re-entry. `hybrid_sand_physics.ps1` checks motion arrest via the execute prologue. `hybrid_environment.ps1` and `hybrid_blade.ps1` cover other beam-server consumers.

Run `tests/hybrid_boss_sand.ps1`, `tests/hybrid_sand_physics.ps1` and `tests/hybrid_boss_light.ps1`. Fixtures extract source branches and stub engine services. They check both hit phases, six-tick protection, first recoil, ballistic samples, collision gates and split credit. The physics fixture isolates two serialized PW templates for syntax checking. Real collision dispatch, skeletal resources, the full closing actions and uninterrupted encounter paths remain unverified.
