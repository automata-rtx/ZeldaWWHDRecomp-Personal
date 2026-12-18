# Moving surfaces at high logic rates

Historical True logic study of port `89264440` and decomp `5cefb0c`.
For Hybrid, use the [current coverage](hybrid-60.md#implementation-and-coverage)
and [accuracy policy](hybrid-60.md#what-counts-as-correct). Hybrid supports
eligible moving walls and landing surfaces. [Tide meshes and hull contact](hfr-sky-sea.md#hybrid-sailing-and-water-contact)
also update between script decisions.
Game paths below start at `decomp/wwhd_src/`.

## What counts as converted

During a moving interval at true 120, the collision surface must occupy
four successive positions. A rider can meet it, move relative to it and
leave it between the original 30 Hz updates. Count physical steps and
contacts separately from animation frames. Verify both original timing
and the response to new input.

In the original study, `include/true60.h` admits actors to the step scheduler.
`include/d/t60_whole.h` can still skip their intermediate logic.
`d/actor/d_a_player_main_04.cpp` requests a 30 Hz hold on such carriers.
`runtime/src/t60/t60.cpp` applies requests on the next frame and
`f_pc/f_pc_executor.cpp` keeps the camera with Link. Preserve this path
for unverified surfaces. Removing the hold alone previously changed
the Forbidden Woods flower's tilt (`include/d/t60_whole_carrier.h`).

## Shared implementation

1. **Use the game's simulation clock.** Use the scheduled step fraction
   `t60::dt()` inside converted movement. One original interval totals
   one unit, whether split into two, three or four steps. Keep the original
   single-step path. Ignore render-only passes. The camera's independent
   wall clock would let a stall move a floor farther than its rider.
   A slow simulation can still slow the world in real time. For the general
   rationale see [physics substeps](https://box2d.org/documentation/md_simulation.html)
   and [bounded timesteps](https://gafferongames.com/post/fix_your_timestep/).
2. **Separate continuous motion from decisions.** For predictable travel,
   derive the route from speed, elapsed time and the intended stops.
   Evaluate turns along their arcs. Check timers and scripted arrivals
   from their causes. Count switch edges and sounds per eligible event.
   Avoid multiplying `cLib_chaseF` by dt twice. For reactive floors, process
   contact changes each step and include all current riders in the load.
3. **Give each collision surface its own history.** Track registration,
   actor identity, background slot, previous/current transform and the
   original interval's starting transform. Publish the collision mesh
   along with the visible model. Preserve the original actor order for
   decisions. A rider processed earlier needs the appropriate previous
   sample. Never advance a controller twice to satisfy a reader.
4. **Carry each rider by the motion it has missed.** A fast rider needs
   one step. A slower rider may need the full interval. Base this on
   actual updates and continuous contact. Keep translation, full matrix
   correction and facing rotation distinct. Correct Link's current and
   old positions, plus the camera's ground reference where applicable.
   Start fresh on boarding, jumps, transfers, teleports, reloads or
   background reuse. A landing must never inherit travel before contact.
5. **Retire the old adjustments per surface.** Check the persistent
   `t60wc::isWhole` marker as well as the current step. Review
   `d_a_player_landline_t60.h` landing suppression and the renderer's
   `carry_at`, Link root and camera-floor corrections. A real curved path
   can be straightened again by the existing visual correction. Keep
   Link and the floor drawn at the same world time.

The main collision entry points are `d/d_bg_s_movebg_actor.cpp`
(`MoveBGExecute`), `SSystem/SComponent/c_bg_w.cpp` (`Move`, `GetTrans`),
`d/d_bg_s.cpp` (`MoveBgProc`, `Move`) and `d/d_bg_s_acch.cpp` (`CrrPos`).
The mesh advances its previous matrix on movement. The scene clears
movement flags each step but computes the global yaw difference at 30 Hz
(`d/d_s_play_8.cpp`, `include/d/d_s_play_t60.h`). Give converted surfaces
their own yaw history before enabling rotational carry. Changing the
global mask alone cannot advance an actor whose execute was skipped.

## Hybrid floor coverage

`fork_surface_rate.h` checks a live publication for the specific carrier.
A rider running first can use the preceding sample. Loss of support, a
held carrier, a changed process ID or an expired sample invalidates it.
Link checks the floor after closing movement and ground correction.
Carried objects and damage reactions use the same eligibility rule.

- **Rope bridges.** A built span evaluates the constrained plank chain
  halfway, rebuilds its collision and checks rope contacts. Finish the
  interval from its original controls with live rider and cut inputs.
  Each submitted rope has its own sword and projectile hit history.
  A cut can register on either half. The load threshold for breaking the
  entire span still accumulates on closing steps. Check a heavy landing
  with both ropes cut for premature collapse and duplicate debris.
  Initial construction and the scripted rider freeze keep their own timing.
  Broken planks can move without supporting anyone.
- **Forbidden Woods lily pads.** Evaluate the animation, joint sway and
  skinned collision halfway. Advance the command clock once per interval
  so braking, waits and restart sounds keep their duration.
- **Rider correction.** Save the three vertices under each tracked rider
  or attached projectile. The native correction keeps its own height
  rules. Skip stale, collapsed or reassigned faces. Test a rider who misses
  a step alongside one who moves twice. Climbing still needs a rigid grip.
- **Light bridges and tower stairs.** Sample the switch or collapse signal
  each half. Check support separately from fades, debris and the script
  that issues the signal. A slower rider cannot delay registration or
  removal. Tower stair transform updates still defer for untracked riders
  to avoid losing half of their movement. Test a full registry, a brief
  landing and a break with an untracked passenger.
- **[Boss arenas](hybrid-bosses.md).** Molgera's active sand refreshes its
  collision heightfield and saved triangles between boss decisions. Check
  the dent, slopes, damage and release together. Gohma's stationary boards
  and valid floor can support two player updates. Kalle's resting flower
  tracks each of the six meshes separately. A scripted move or invalid
  replacement can still require the original update.

## Coverage and rollout

Start with the lift floor and an accelerated lift. Then test a rotating
deck before broadening the conversion. Keep a per-profile opt-out.

| Family | Source examples under `d/actor/` | Critical check |
|---|---|---|
| Straight lifts | `d_a_obj_hbrf1.cpp`, `d_a_obj_hlift.cpp` | Wait, travel, braking, exact stop and one arrival event. Hlift also rotates and vibrates. |
| Waypoints and externally driven lifts | `d_a_hmlif.cpp`, `d_a_obj_flame.cpp`, `d_a_mflft.cpp` | Preserve path branches, reversals and controller order. |
| Walkable decks | `d_a_obj_pirateship.cpp`, `d_a_obj_ikada.cpp` | Travel, bob, yaw, water, door alignment and collision registration. Link's own sailing boat uses separate attachment logic in `setShipRidePos`. |
| Multiple surfaces on one actor | `d_a_obj_ferris.cpp` | Five gondolas and one wheel have separate matrices. Check boarding and counterrotation. |
| Rider feedback and puzzles | `d_a_leaflift.cpp`, `d_a_obj_balancelift.cpp`, `d_a_obj_movebox.cpp`, `d_a_obj_swpush.cpp` | Separate per-step contact from accumulated weight, tilt, pressure timers and push counts. |
| Deforming surfaces | `d_a_bridge_exec.cpp`, `d_a_bwdg.cpp`, `d_a_sk2.cpp` | Preserve previous vertices, triangle-relative attachment, heightfields and animated collision. A rigid transform alone is insufficient. |
| Other motion sources | `d_a_tag_waterlevel.cpp`, `d_a_obj_tide.cpp`, `d_a_player_main_03.cpp` | Water height and collision can run at different rates. Conveyor travel already takes dt. |

Use `include/d/actor/d_a_mtoge_t60.h` as the example for exact travel
and physical mesh updates. `d_a_msw_t60.h` illustrates previewing sway
and recomputing the endpoint from rider feedback. Confirm its profile
is enabled before relying on it as a working reference.

**Inventory.** A scan of 618 actor source files found 124 movement or
deformation leads, 104 with a whole-frame guard. Registration and ride
callbacks expanded the list to 137 files. Group split files by profile,
then track each collision instance, controller, motion type, riders and
test status. Doors, static props and unrelated `Move()` calls are possible
false positives. During approved playtests, trace registrations, movement,
contacts and releases to expose indirect calls missing from the scan.

## Verification before enabling a family

- A calculation using Hbrf1's travel constants gives 750 units in 75
  original intervals, or 2.5 seconds of travel excluding waits. The
  same endpoint held in an isolated calculation at 30/60/90/120 and a
  repeating 4/3/3 step schedule. Hlift's first acceleration from rest
  gives 0.3 units in the original. Four naive speed and position updates
  yield 0.1875. These are arithmetic checks only.
- Keep `decomp/tools/verify/units/_t60/` scoped to legacy compatibility.
  The existing Hmlif spec expects unchanged early state. Exercise actual
  intermediate mesh movement independently in the Hybrid harness.
- For Hybrid, first run the same route without a change in rider load.
  Check travel, speed, yaw and stop times against the uninterrupted 30 Hz
  route. Derive the half-step transform from the stock motion law and
  verify the collision mesh there. Reject drift beyond justified rounding
  bounds. Finer integration that changes Hlift's first 0.3 units fails.
- With timed input, verify any changed boarding or release against the
  swept paths of both rider and surface. Trace that contact to any changed
  outcome. Check rider offset, heading, puzzle state, delivery order and
  one-shot effects.
  Reuse the Kita landing, Windfall gondola 3 and Helmaroc stair cases
  documented in `include/true60.h`. Their historical results cover the old
  timing and cannot establish improved responsiveness.
- Separately inject input between boundaries. Test boarding, walking,
  jump-off, reboarding, changing rates, mixed-rate passengers, a paused
  lift and a disappearing floor. Check that contact changes before the
  next original tick without extra triggers. Existing scripted presses
  have step timing. Stick changes need a matching test path.
- Adapt `decomp/tools/true60/pair60.sh` to Windows/Vulkan before using
  it. Use serial runs on the one dev install with an isolated test save.
  No gameplay runs were performed for this study.
