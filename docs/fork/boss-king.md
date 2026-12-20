# Tower encounter in Hybrid

## Actor changes

- `d_a_gnd_exec.cpp::daGnd_Execute` and `d_a_pz_exec.cpp::_execute` run combat before the whole-actor guard. Both passes move, correct terrain, play animation, calculate joints and register native shapes. Zelda's battle placement is `mArg == 0`. Demos, creation at dt=1 and orphan closes keep whole turns. Frozen Ganondorf and the finish action withhold shapes. Zelda skips submission during events or with an unread target hit outside fighting modes.
- `d_a_gnd_step.h` keys continuation by guest actor, process ID and running step. A stopped pair spends no motion. A missing live turn breaks continuity. Only the scoped dt=1 command crosses fast units via the existing runtime latch. Continuations are host file statics local to their producer, assuming one fighting pair.
- `d_a_gnd_move.cpp::gnd_move` issues one action on opening. The close continues steering and homing. Attacks and parry types survive both passes unless interrupted. `d_a_gnd.cpp::pos_move` splits the doubled vertical displacement and velocity-first horizontal chase. `damage_check` reads both passes. Recoil and protection start on the consuming phase.
- Zelda updates circle travel, dodge, aim and defence in `d_a_pz_mode.cpp`. Bow release stays at close. Existing `d_a_arrow.cpp::ShieldReflect` sets 0x23 under lock-on. Ganondorf cancels the swing on the first step that sees the request. The camera handles it once on the closing step.

## Evidence and remaining checks

Run `tests/hybrid_king_motion.ps1` and `tests/hybrid_boss_king.ps1`. Extracted production branches cover jump and stride equations, terrain interruption, command continuity, parry windows, phase thresholds, both hit phases, Zelda movement, release order, shot selection and chest filtering. Engine services, joint matrices, hit delivery and parts of dispatch are simulated. Follow is exercised directly. Its normal entry remains unproven.

- **Opening and melee**. Attack choice and RNG run once per pair, earlier than the closing search. Check inter-actor RNG order, moving-target turns, actual joint sweeps and Link's first accepted guard on both phases. Validate repeated contact, separation and re-entry with the shared collision server.
- **Zelda knockdown and recovery**. Check the one-shot request, camera, reward and voice through stop, event takeover and cancellation. A skipped live turn can discard deferred work. Verify long curved paths and wall reversals against independent geometry.
- **Reflection and finish**. Trace hand to release to shield to chest, including lock loss, near misses and late type 4 input. Verify one phase change and one stage transition. Actor fixtures cannot establish paired collision outcomes, transformed-unit linkage or game behavior.
