# Hybrid shutter arrivals

The inside of a shutter can double as the exit back outside. At Dragon Roost, the two entrances from `M_Dra09` to `M_NewD2` put Link on or just inside the return polygon. The shutter script moves him farther onto that polygon before walking him clear.

| Room | Axis | Return floor | Spawn | Script placement | Goal |
|---|---|---|---|---|---|
| 7 | X | 5650–6300 | 5650.072 | 5750 | 5400 |
| 10 | Z | 4450–5300 | 4450 | 4550 | 4200 |

The last session log identifies the approach. The stage data establishes the overlap. Neither records the tick that started the return. The original compulsory-event check can accept an exit while the event manager is idle, including before a queued start becomes active. Hybrid samples that floor on both gameplay steps. Whether the problem is exclusive to Hybrid is unresolved.

## Handoff

- [Player initialization](../../decomp/wwhd_src/d/actor/d_a_player_main_04b.cpp) selects mode 6, event 207 (`SHUTTER_START`). [The arrival helper](../../decomp/wwhd_src/include/d/actor/d_a_player_arrival_hybrid.h) associates that start with Link's process ID and event field across generated units.
- [`checkFallCode`](../../decomp/wwhd_src/d/actor/d_a_player_main_03.cpp) ignores ordinary grounded exits in the arrival room before any timer, event request or scene change. This covers the queued event, script, fade and continued overlap. Link's travel, facing, movement speed and input are unchanged.
- A grounded sample on clear floor after handoff restores normal exits. A fresh door command or grounding in another room after the start order also releases the guard. A missing floor sample cannot clear it. Falls, swimming, gliding and special exits keep their existing checks.

## Verification

Run `tests/hybrid_arrival.ps1`. It compiles the start selector, initialization handoff and exit decision with simulated floor queries, event state and scene transfer. It exercises both tick phases, delayed starts, the fade, losing ground, cancelled scripts, process reuse, leaving and returning, other start modes and the unguarded failure. Keep script orders at their existing cadence to avoid duplicate starts. Check for one order and one transfer in each direction in play.

**Playtest pending.** Enter the dungeon with the stick centered, wait through the fade and walk fully inside. Turn around and leave, then re-enter. Repeat with forward input held. Check both doors if accessible. An unrelated automatic transition or an entrance using a different start mode needs a separate trace.
