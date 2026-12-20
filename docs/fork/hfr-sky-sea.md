# Sky, waves and camera release

Hybrid bypasses unchanged-draw replay. For a comparable legacy baseline,
turn off **F1 → Graphics → Frame rate → Faster rendering
(replays unchanged draws)** and restart. **Record graphics on a second
thread** can stay enabled. Test during sailing with player control. The
title camera moves and cuts, but the title uses the 30 Hz logic fallback.

## Sea and cloud drawing

`runtime/src/interp_fx.cpp` calls `fork/sea_sky_t60.h`. Set
`WWHD_FORK_SEA_SKY=0` before launch to disable these three changes.

| Change | Why it matters |
|---|---|
| Ripple scroll | Fast decomp can lose the guest return address. `hook_0246C7C8` records the scroll matrix at `mpMaterial + 0x268` so `hook_028E93CC` can identify the correct translation for intermediate frames. |
| Wave height | During aligned true logic, `hook_0246C5E8` reads the grid and origin at the same world time as the ship. Blending an already stepped grid a second time made waves pulse. |
| Back clouds | `hook_024D1D44` divides each executed step's scroll by the current step count. `hook_024D1C44` skips the extra blend on those draws. This keeps the intended speed as the rate changes. |

## Hybrid sailing and water contact

During ordinary sailing, `fork_sailing.h` splits tiller movement, turns,
acceleration and travel. A jump can start on either step. `setYPos` checks
the water at the moved hull each time. A brief crest can cause an earlier
landing on the same arc. Check the speed loss, splash and recovery once
per landing. The sea drawing switch above leaves these physics unchanged.

`dKy_Execute` runs the wind chase on both steps. Weather decisions and
random draws retain their original cadence. `forkWindChase` preserves the
clamped wind curve. `wwhd_fork_sail_wind` gives the helm the correct wind
for its place in the update order, so a steady gust cannot change travel
just because the ship sees an extra sample. See the
[offline ramp test](../../tests/hybrid_actor_validation.md#ground-controls-and-sailing).

For tide surfaces, `d_a_obj_tide.cpp` updates eligible collision meshes
between script decisions. Test reversing a Tower switch, including the
last animation step. Rescue timers and scripted transitions still run once.

## King of Red Lions sail

The ship places the mast and writes the sail angle, furl and wind commands.
In paired Hybrid, `daGrid_c::_execute` (profile 0xAB) calls `ho_move` on
both steps while the sail is deployed. It regenerates all 85 points and the
front and back normals from a rest mesh, waves, twist and wind. Legacy
True logic retains its extrapolated intermediate picture.

[`d_a_grid_hybrid.h`](../../decomp/wwhd_src/include/d/actor/d_a_grid_hybrid.h)
keeps the starting angles, phase, gains and opacity for one pair. Each
evaluation uses live inputs. The midpoint takes half the original bounded
change. The closing step uses the full interval from the same start,
including odd angular remainders. The amplitude wave trails the ripple by
one original interval. The stock smoothing helpers already adapt to step
length, so the sail requests their full increment before taking its share.
Opening and sail-switch counters spend one count per pair. Twice the
decrements would halve the effect duration.

`grid_t60::drawBegin` sends position and normal arrays as
`kFloats | kUnitVecs`. The old frame-end blend would discard the new
midpoint. `t60_draw.cpp` uses adjacent samples, normalizes both faces and
resets incompatible history. `hook_021625DC` follows the simulation's
current pair through F1 changes and uploads the result once.

For playtesting, compare both sails while raising, turning across the wind
and furling. Watch the edge against the mast and the light across the fabric.
Check switching Hybrid during a turn. The [offline fixtures](../../tests/hybrid_actor_validation.md#ground-controls-and-sailing)
use a synthetic mesh and simulated GPU services.

## Camera release

The orbit uses recent stick input while the scene can be several steps
behind. An immediate return to the older view can reverse the last part
of a turn. `runtime/src/fork/cam_release.h` keeps the recent direction
until world time catches up, then fades its weight. Set
`WWHD_FORK_CAM_RELEASE=0` for the upstream release behaviour.
See [movement and camera](hfr-play-issues.md) for fixed-angle jitter.

## Remaining checks

- Pan past the horizon, then hold still. Compare the ripple rate, wave
  position against the hull and cloud speed at 30 and 120 fps.
- In legacy modes with replay enabled, `cheapib_models.h` can update models outside the sky
  draw where `sky_placed()` normally applies. Replayed passes can also skip
  direct cloud scroll writes. These are possible sources of lag. The cause
  of the title ship flicker remains unconfirmed.
- If artifacts persist with replay off, inspect `drawVrkumo` for use of a
  newer camera and `daSea_packet_c::draw` for a seam between the blended
  grid and distant flat rows.
