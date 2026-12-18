# Hybrid miniboss status

Partial coverage. Actor paths below are relative to `decomp/wwhd_src/d/actor`.
`d_a_mini_hybrid.h` pairs steps by guest address, process ID and adjacent active step number.
The opener runs before the whole-frame guard. Each pair is written and read within
one translation unit. Big Octo children notify their parent through guest fields.
Collision uses ordinary Set. The server owns pair filtering and duplicate suppression.
No shared host static is required between these units.

| Fight | Physical steps | Remaining restrictions and checks |
|---|---|---|
| Big Octo, E1/E2 | `d_a_daiocta.cpp` oct_midpoint and oct_pose advance live modes 1–4, water, rise, turn, joints, six spheres and 17 capsules. A brief suction crossing is remembered. `d_a_daiocta_eye.cpp` _execute reads waiting eyes before submission. | Parent damage arbitration, random eye targets, scale sequence and suction/death scripts close once. Check both execution orders with simultaneous final eye and bomb, rotating sockets and a ship crossing the cone. A stale eye flag or a new animation starting halfway through the pair could change death timing. |
| [Wizzrobe](boss-wizard.md), D0 | `wz_begin` and `wz_motion` cover aiming, cast interruption, normal and lethal recoil, hammer recovery, joints and terrain. Spells and active fire update contact. | Check the start of ice and light on the next pair, frozen carry, shatter rewards, rod placement and one summon or door request. |
| Mothula, CC | `d_a_gm.cpp` gm_begin and gm_finish read damage before each leg. Flight, dive entries and recovery, wall 40–43, wind 20–22, recoil, ground attacks and detached wings share gm_travel. Commands and timers run once. Wing creation and child calls wait for close. | Check grazing walls, interrupted throws and last-wing transitions with real joints. Opening command draws can change RNG order across actors. Ice and demos use the native clock. Check thaw, cancellation and reward timing. |
| Morth, CD | `d_a_ks_exec.cpp` ks_jumpBegin and ks_jumpLeg split types 4/5 in MOVE 0–2, ATTACK 10–12, leaf gust 20–22 and airborne release 43. ks_jumpContact handles interruption and shield recoil. ks_rideBegin splits attached joint 41 following. | Release 43 skips midpoint Set. Joint selection, detachment 42 and parent-death arbitration remain on the original clock. Check leaf launch, rising then drifting, roll-off near an attack, one burden increment and parent death during launch. |
| Stalfos, BE | `d_a_st.cpp` runs both midpoint handlers before the picture guard. `hybrid::closing` and `parts::current` match the actor, process and adjacent active steps. This preserves travel, hit protection and attachment timing across a pause. | Ice, demos and moving terrain can replace movement. Check thaw, scripted placement and reassembly on a moving floor. Keep the action and reward decisions single to avoid repeating a launch, attachment or drop. Check a stolen mace and a final head strike. The extra knockback field has no HD writer per `d_a_st.h` at 0x2028. |
| [Darknut and Mighty Darknut](boss-darknut.md), CE | `tn_midBody` uses the corrected cylinder for separation between participating actors. `prepareDamage` accepts an exposed body hit after a guard. `tn_guardSample` advances the shield pose. | Test simultaneous shield and body hits, armored and cape variants, interrupted knockdown and a slow neighbor. Check that the closing native push never repeats an earlier correction. |

## Offline evidence

Run `tests/hybrid_mini_combat.ps1`, `tests/hybrid_stalfos.ps1` and
`tests/hybrid_st_parts.ps1` separately. Mini checks transformed syntax for seven
units and exercises selected actor branches with synthetic guest memory. Independent
checks include capped falls, drag, flight, stun, interruption, unread shapes and
rise. Use `tests/hybrid_mini_combat.ps1 -MothulaOnly` for GM and KS in isolation.
Dive checks exercise stand-off, launch, braking, a two-probe wall stop on
either leg and recovery and ground spawn calls with synthetic services. Tests
exercise both arrow, ice and wind hit phases, one flight bearing, throw drag,
pursuit, launch, shield recoil and both release legs. Attachment covers entry to
the first follow leg. Throw tolerance is one float spacing near 35 units rounded
up to 0.000004. Morth damage and engine services are stubbed.
Rise midpoint tolerance is one float spacing at 299 units (0.000032 rounded up).
Engine services, matrices, Link and terrain are simulated. Stalfos also exercises
collision and Link response with negative controls. These checks establish neither
live encounter timing nor complete end-to-end hit delivery. No game run.

### Stalfos pause checks

`tests/hybrid_st_parts.ps1` reports `paused-flight`. From y = 300, z = 0,
vertical speed 40 and forward speed 9, move before gravity gives
`y(t) = 300 + 40t - 2.5t(t-1)` in original ticks. The exact midpoint is
y = 320.625, z = 4.5. Two paused steps used to lose the first leg and
produce y = 358.125, z = 13.5. The close now reaches y = 340, z = 9,
vertical speed 35. The fixture follows the next interval, rejects stale legs
after two missed live steps or a process replacement, and checks both recall
routes, the final attachment, skull relaunch and one deletion. The intact
fixture checks patrol travel and retries around both protection boundaries.

Both regular fixtures check sustained overlap across a menu pause and
hit stop. Attack submissions keep their raw step tags. Stalfos blade
targets and the blade server pair samples by active step. Projectile
history still requires consecutive raw submissions.

- `tests/hybrid_stalfos.ps1` previously counted two blocks on one mace
  swing. With `combat::Attack` in `fork_enemy_server.h`, the same shield
  now blocks once. A rejected strike can retry. After two skipped live
  turns the closing contact and the next swing each reach the guard.
- The `head-damage` checks in `tests/hybrid_st_parts.ps1` previously saw
  a second spin contact at step 5 without a second health debit.
  `blade::Sweep` in `fork_blade_server.h` now delivers the overlap once
  across a pause. Omit the spin at steps 5 and 6 while the skull continues
  to execute and both colliders report fresh contact at step 7. Protection
  still prevents a second debit if the spin already landed at step 4.
- For a spin that first connects at close, the cylinder moves from z = −154
  to −152 against a combined radius of 153. The receiver gets +4 per
  original tick across either pause and the source keeps +2. A skull still
  protected at midpoint sees the initial full-frame spin with zero vector.
  A new submission after a live gap keeps +2. The fixture samples the
  vector inside the simulated collision callback.

At protection expiry a single spin hit used to disappear if the skull
missed its closing turn. `parts::target` records the skull's own turn at
submission. If the skull resumes on a midpoint, `parts::unread` keeps
the confirmed hit out of the collision list so the next check cannot
clear it. `damage_check` reads it once at the next decision, even without
another overlap. The fixture omits one or two live turns and checks both
resume phases with a valid hit, changed attacker, retired hit and
intervening skull decision. Only the valid hit takes health from 14 to 10.
These omissions are synthetic.
