# DLSS and DLAA research

**On hold.** The current experimental temporal option uses FSR 3.1 at
native resolution. There is no DLSS, DLAA or NVIDIA frame generation
integration in this fork.

## Available inputs

`runtime/src/gfx/taa.h` and `gfx/vulkan/reproj.cpp` provide projection
jitter, depth, current and previous cameras, and history resets on cuts
and size changes. `taa_in_place` runs after game post-processing and before
the HUD. Its motion vectors describe camera motion. Moving characters,
water and particles can still leave trails.

## Proposed object motion prototype

1. Preserve the blocks submitted by `OP_J3D_DESC_DRAW` for each presented
   frame. These contain the drawn pose, including interpolation. The model
   block rotates through buffer slots. Carry a stable instance identifier
   from `J3DNativeDesc.cpp` and handle buffer reuse, respawns and missing
   history.
2. Try a translated vertex shader variant that computes position again
   from the previous view, model and skinning data. Remove the projection
   jitter difference. Reject unsupported layouts safely.
3. Replay moving draws against scene depth into a motion target. Check
   depth equality, occlusion, alpha tests, coverage and GPU time at 120 fps.
   Keep camera vectors where object motion is unavailable. Sea grids,
   cloth, vegetation and particles need separate coverage.

Before integration, verify current NVIDIA requirements for Vulkan resource
states, exposure, vector units, jitter and history resets. Super Resolution
also needs independent render and output sizes, appropriate mip bias and
a decision on where bloom and other post-processing run. Evaluate frame
generation separately.
