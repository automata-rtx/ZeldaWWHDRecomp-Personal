# Hybrid boss fights

Select [Hybrid 60 Hz](hybrid-60.md) in F1. The renderer can run faster than either gameplay clock.

- Every 16.7 ms the physical step can update motion, joint placement, attack and vulnerable shapes, contact and physical response. Damage may be read by the receiving actor on its next step. The collision server runs after actor execution.
- Every 33.3 ms the encounter chooses actions, draws random choices and advances its script. Keep attack durations, invulnerability, phase changes, spawn counts, music cues and rewards on their intended timelines. A second physical sample must never grant a second decision or spend an extra timer tick.
- A hit can interrupt motion. With no interaction, splitting a step must preserve the original trajectory and velocity. Velocity-first motion advances by half the initial velocity plus 3/8 of the acceleration on its first half. Movement before acceleration uses minus 1/8. Ganondorf has two vertical additions per gravity change.

Paired movement uses `hit_clock::stamp()` to exclude hit stop. Resuming a paused move must finish the outstanding half. Replacing the actor or missing a live turn must discard it. `tests/hybrid_skull.ps1` checks these cases across four timing helpers and checks the loose skull in the Jalhalla fight.

## Interruptions to test

- Freeze a petal capture or a detached Stalfos bone in flight. Compare Link's pull, petal angle and the bone's next position and speed with an uninterrupted move.
- Pause after Helmaroc accepts the fourth mask hit or lethal damage. The next eligible decision must still run once. Repeat with a shattered frozen enemy and count drops, switch writes and deletion.
- Kill two split Poes just before Jalhalla reforms. Read the last valid collisions before advancing the countdown. Changing actor execution order must preserve credit.
- Hold a guard or spin overlap through a freeze. Count contacts as well as health changes. A second contact can replay a reaction even when invulnerability prevents more damage.
- End a sword swing immediately after its last valid contact. Freeze before the swing or on either side of that contact. The finishing hit should still count once. With an arrow or boomerang already in flight, resume from its last position and check a part it passed before the freeze.

## Collision timing

Link submits his sword, spin and Skull Hammer at the physical pose. The hammer's extra sweep is specific to boss parts. Vegetation retains the original hammer check. Arrows stop at terrain. Reflections start a new path.

`fork_boss_live.h` records real attack and target registrations in `cCcSState::ChkAtTg`. A miss counts as evidence. When an actor submits one part but disables another, the second part cannot retroactively take a hit when it reopens. The native veto precedes delivery. Each independent part keeps its own result slot.

`fork_boss_contact.h` retains closing recovery for compatible parts without an earlier live registration. It needs consecutive samples, the same participants and shape, stable masks and a supported path. A changed joint offset or a teleport cannot establish a straight path. `fork_boss_guard.h` supplies the earlier facing to both shield readers. A cancelled cut cannot reopen an attack.

## Fight checks

| Encounter | What to check on both steps |
|---|---|
| [Gohma](boss-forest.md) | Release the tail early and late. Check the floor, fire, claw, eye opening, one crack per impact and rematch. |
| [Kalle Demos](boss-forest.md) | Cut the last two vines, land on a moving petal, cross the centre. Check one collapse, capture, escape and rescue. |
| [Gohdan](boss-tower.md) | Dodge a beam near a wall. Shoot both eyes. Throw a bomb as the mouth closes or the fuse expires. Check capture priority and one explosion. |
| [Helmaroc King](boss-tower.md) | Cross a gust and a collapsing stair. Check peck destruction, ground contact and a single fourth-hit mask scene. |
| [Jalhalla](boss-sand.md) | Interrupt illumination, dodge a flung skull, compare walls and spikes, kill two Poes near reformation. Check one credit per death. |
| [Molgera](boss-sand.md) | Cross moving sand, hook and release the tongue near expiry. Check larval flight, bite, bounce and round progression. |
| [Phantom Ganon](boss-phantom.md) | Return a ball with sword and bottle at the edge of protection. Check curved shots, clones, one reversal and rematches. |
| [Puppet Ganon](boss-phantom.md) | Cut paired strings, wait for reattachment, hit head and core near each other. Check spider descent, snake steering, stun priority and form changes. |
| [Ganondorf](boss-king.md) | Test a grapple launch during Zelda's shot, frontal and rear attacks, parry, recoil, reflection and finisher. |
| [Other encounters](boss-mini.md) | Hit separate Big Octo eyes, interrupt a [Wizzrobe](boss-wizard.md) cast, strike a Mothula during a dive and cross a [Darknut](boss-darknut.md) guard. |

## Boundaries to verify

- Mothula's body protection starts on the damage read. Check eight full
  original intervals from either half, including a freeze between steps.
  Other behavior timers keep their original decision cadence.
- When Phantom Ganon's orb begins steering at the closing boundary, its
  range and turn use the same starting pose. Check both homing modes,
  the last protected half and a return at expiry. Steering must never
  open the reflection gate early.

- The scheduler check in `tests/hybrid_actor_gate.h` reaches both steps for 34 encounter profiles, including bombs. Each actor also has its own action and contact conditions. A scheduler pass alone cannot establish that every attack reaches both steps.
- Check the first playable turn after a script, the last vulnerable turn before a phase change and a hit during an animation change. Phantom's opening translation belongs to the script. Ganondorf's finishing sequence suppresses ordinary attack shapes.
- Supporting actors have separate restrictions. Check [mixed riders and tower collapse](boss-tower.md), [elemental states](boss-wizard.md), [Stalfos reassembly and Morth detachment](boss-mini.md) in addition to the main actor.

## Evidence

Run `tools/fork/hybrid-check.ps1`. See [actor validation](../../tests/hybrid_actor_validation.md) for what scheduler, actor and contact checks establish. Controlled services and synthetic geometry cannot verify a complete fight. In play, test hit stop, interruption, mode changes, re-entry and victory rewards. Record the first divergence and its effects on both participants under the [Hybrid policy](hybrid-60.md#what-counts-as-correct).
