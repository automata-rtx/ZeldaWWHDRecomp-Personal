# How true logic shares time with the 30 Hz world

This note describes legacy True logic. [Hybrid 60](hybrid-60.md) uses two
physical steps per original interval at every output cap. Its ordinary
ground controls can respond to a new input on the second step. See
[control and sailing checks](hybrid-60.md#control-and-sailing-checks)
for comparisons with True 120.

At 120 fps the decomp build schedules four steps per original frame.
`f_pc_executor.cpp` runs converted actors on each step. Other actors update
once at frame end. Some converted actors still decide movement once per
frame and supply intermediate poses. The scene normally runs first.

The renderer draws between two known world states. To keep Link on a
moving deck, `t60_draw.cpp` normally aligns his pose with the deck at the
same world time. At a steady four steps this places the aligned picture
three steps behind the newest simulation state. This offset alone cannot
predict total input latency. Manual camera rotation can use newer input
while the centre follows the aligned world.

## Link on foot and on moving floors

During ordinary running, Link samples the stick, turns and changes position
on each active step. Normal acceleration is decided on the first step and
held while the action stays the same. Early steps can use the projected
full turn for travel. The last step reconciles horizontal position with the
original frame's move and collision corrections. See `setNormalSpeedF`,
`d_a_player_heading_t60.h` and `lkT60_posAdd` in the decomp.

On a floor that only moves once per original frame, Link can request
30 Hz updates for the next frame. The camera follows that restriction.
This also applies to some actors listed as converted. Their intermediate
poses are visual only. The [stick timing change](hfr-play-issues.md#right-stick-timing)
does not change Link's movement or override that restriction.

## Short frames and transitions

`runtime/src/fork/short_frames.h` lets the scheduler and input lookahead
use a smaller compatible step count when the planned passes cannot fit
the selected rate. At 120, three passes can run at 90 and two at 60.
Set `WWHD_FORK_SHORT_FRAMES=0` to compare the upstream fallback. Events,
menus and other restricted states can still run at 30 Hz. Test ordinary
gameplay outside the title sequence.

`interp.cpp` finishes an active frame before changing schedules or entering
fast-forward. Loading state discards the old frame. This keeps partial
updates from crossing a rate change.

## Why the world still updates at frame end

Moving every 30 Hz update to the first step would make the next pose
available earlier. It would also change which positions scripts, collision
and contacts read. A platform could collide at its final location while
the player still sees it partway there. This needs coordinated changes
across systems. The fork retains the current order. Revisit alignment
through `all_visible_converted()` as upstream converts more world systems.
