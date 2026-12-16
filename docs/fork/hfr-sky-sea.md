# Sky, waves and camera release

For a baseline, turn off **F1 → Graphics → Frame rate → Faster rendering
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
- With replay enabled, `cheapib_models.h` can update models outside the sky
  draw where `sky_placed()` normally applies. Replayed passes can also skip
  direct cloud scroll writes. These are possible sources of lag. The cause
  of the title ship flicker remains unconfirmed.
- If artifacts persist with replay off, inspect `drawVrkumo` for use of a
  newer camera and `daSea_packet_c::draw` for a seam between the blended
  grid and distant flat rows.
