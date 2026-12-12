# Personal fork: goals and conventions

Fork of [ZeldaWWHDRecomp/ZeldaWWHDRecomp](https://github.com/ZeldaWWHDRecomp/ZeldaWWHDRecomp)
(`automata-rtx/ZeldaWWHDRecomp-Personal`). Target: Windows, Vulkan renderer, **decomp build**, NVIDIA RTX.

Building and running the dev install: [build.md](build.md).

Each feature gets its own doc in this folder (`docs/fork/<feature>.md`) once work starts on it:
what was changed, where the hooks are, how to test it, and what is left.

## Merge-friendliness rules

Upstream moves fast (dozens of commits a week). Every fork change must be cheap to rebase/merge:

- **New code goes in new files** under fork-owned paths: `runtime/src/fork/`, `runtime/src/gfx/vulkan/fork/`,
  `docs/fork/`, `third_party/<sdk>/`. Prefer adding a file over growing an upstream one.
- **Upstream files get hooks, not bodies**: a one-line call, `#include`, or CMake `include()` at a stable point,
  marked `// FORK:` so `git grep "FORK:"` lists every touch point. Keep each touch to a few lines.
- Prefer the port's existing extension points (guest function hooks `hook_XXXXXXXX`, `game_hooks`, `interp_*`,
  `taa::` camera/jitter interface, settings/menu tables) over editing decomp sources. Decomp (`decomp/` submodule)
  edits are a last resort and must be documented, since that submodule is pinned by upstream.
- Settings added by the fork live in their own block/section and use a `fork.` prefix where the settings system
  allows, so they never collide with upstream keys.
- Remotes: `origin` = this fork, `upstream` = ZeldaWWHDRecomp.
- Branches: **`pre-release`** is the working branch, based on upstream's pre-release (`upstream/devel`, started at
  `7ea8c569`, the `devel-build` tag). Day-to-day work lands here; pull in new upstream pre-releases by merging
  `upstream/devel` into it. **`main`** only receives `pre-release` at significant milestones.

## Goals

### 1. High framerate done properly
- **Interpolated 120 fps (30 Hz logic)** is the closest to right today. Fix what it still gets wrong: the **sky**
  (clouds/sky dome) and **distant waves** step at 30 Hz or lack interpolation. Starting points:
  `runtime/src/interp*.cpp/.h` (notably `interp_kankyo.cpp`, environment draw state), `docs/sky-and-clouds.md`.
- **True-logic modes (60/90/120, decomp only)** run logic per presented frame but inherit 30 fps assumptions:
  choppy animations and inconsistent timing. Goal: find the systems that still tick per 30 Hz frame (or tick per
  step with 30 Hz-tuned constants) and make them step-correct. Code: `runtime/src/t60/`, `docs/decomp-notes.md`.
- Decide later which path is the long-term default; both should end up visually clean.

### 2. Image reconstruction: NVIDIA DLSS
- Add **DLSS Super Resolution / DLAA** on Vulkan, following NVIDIA's DLSS programming guide exactly (no shortcuts):
  correct sub-pixel jitter sequence and phase count, jitter fed back to DLSS, **per-pixel motion vectors including
  moving objects** (not camera-only), depth, exposure handling, negative texture LOD bias for the render scale,
  inputs before post-processing/HUD where the guide requires it, history reset on cuts, correct resource
  formats/states, recommended quality modes and dynamic resolution support.
- Frame Generation / Multi Frame Generation is a later, optional goal (needs Reflex + Streamline integration).
- **Upstream pre-release (devel @ 7ea8c56) already has useful groundwork** (#1033, #1039, not yet on our `main`):
  - `runtime/src/gfx/taa.h/.cpp`: Halton(2,3) jitter applied through the camera's HD projection offset, camera
    history and cut detection, view-projection helpers. Reusable as DLSS's jitter/camera plumbing.
  - `runtime/src/gfx/vulkan/fsr3.cpp` + `reproj.cpp`: FSR 3 at native res, the scaler hook point before the HUD,
    and **camera-only motion vectors** reprojected from depth. Moving objects leave trails, which is the main gap
    DLSS needs closed (object motion vectors from previous-frame model matrices / skinning).
  - SMAA as a fallback AA option.
  - These are on our `pre-release` branch. Plan: add DLSS as another temporal scaler behind the same interface
    rather than replacing theirs.

### 3. GamePad as hold-to-show picture-in-picture
- Today: `window` / `pip` / `auto` / `off` / `gamepad` modes (`docs/gamepad-display.md`); auto shows PiP for menus.
- Goal: a **hold** mode: the GamePad PiP appears only while a chosen input is held (Steam Controller: thumb resting
  on the left touchpad), and while shown, a second input (right touchpad) drives the GamePad touch screen as a
  cursor/touch, so items can be equipped quickly. Release hides it.
- Needs: a binding for "hold to show", touch-emulation mapping from a touchpad/stick into PiP coordinates, and a
  visible cursor. Code: overlay/PiP and input mapping (`runtime/src/input_map.*`, `runtime/src/overlay/`).

### 4. Higher resolution post-processing (bloom)
- Bloom is core to WWHD's look and should stay, but its low internal resolution is visible at high output
  resolutions (blocky/shimmering glow).
- Goal: render bloom's downsample/blur chain scaled to the output resolution (or a higher fixed fraction), keeping
  the original's look and intensity; optional quality setting. Must compose correctly with DLSS (bloom after the
  upscaler, at output resolution).
- Starting points: the existing Bloom strength setting (`docs/sky-and-clouds.md`), `docs/hdr.md`.
