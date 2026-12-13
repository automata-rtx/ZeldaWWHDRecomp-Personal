# Fork: NVIDIA DLSS, what it could do here (research, 2026-12-12)

Hardware: the user's GPU is an RTX 5090 (data/setup.log), so DLSS Super Resolution / DLAA, Ray Reconstruction (not
relevant: no ray tracing), Frame Generation and Multi Frame Generation are all supported. Renderer: the port's own
Vulkan backend (`runtime/src/gfx/vulkan/`). Nothing implemented yet.

## What upstream already has (the hard part of a DLSS integration)
The Anti-aliasing setting "Temporal (experimental)" (#1033, `gfx/taa.h`, `gfx/vulkan/reproj.cpp` `taa_in_place`) runs
AMD FSR 3.1 (`gfx/vulkan/fsr3.h`) as TAA, and already produces DLSS's required inputs:
- **jitter:** Halton(2,3), 8 phases, applied through the game camera's HD projection offset, one per presented frame
  (frame interpolation and true logic each get their own);
- **depth** (copied to R32F) and **camera matrices** of this frame and the previous one;
- **motion vectors**, reprojected from depth and the two cameras: **camera motion only**; moving objects (Link, enemies,
  the boat, waves, particles) have none, so they ghost / trail (documented upstream);
- **reset** on camera cuts and size changes;
- placement **before the HUD**, at the TV picture's own size (render size = output size: anti-aliasing only, no
  upscaling).
So a first DLSS step is a drop-in in that slot: `fsr3::run(f)` -> the DLSS evaluate call with the same inputs, at
render size = output size: **DLAA**.

## Where it falls short of NVIDIA's guidelines
1. **Motion vectors for moving objects (biggest quality gap).** NVIDIA requires motion vectors for everything on screen.
   Camera-only vectors give ghosting on Link, the boat, enemies, water. The data exists: the runtime keeps every model's
   joint matrices per step (frame interpolation, `t60/t60_draw.cpp` history), so a previous-position per vertex is
   known. Missing: writing it out. Options: (a) a velocity output added to the translated GX2 vertex/pixel shaders
   (`gfx/vulkan/draw.cpp` shader translation; a second render target on the main scene pass); (b) a separate
   velocity pass that redraws the skinned models only. Either is the largest piece of work here.
2. **Placement in the pipeline.** NVIDIA wants DLSS after the 3D scene and before post-processing (bloom, depth of field,
   tone mapping, colour grading), with the HUD after. Upstream's slot is after the game's post-processing (the TV
   picture just before the HUD): bloom and DOF are fed in already applied. For DLAA that is tolerable; for real
   upscaling it is wrong (bloom computed at the low size, then upscaled). Proper fix: run DLSS at the end of the scene,
   before the game's bloom / DOF passes, and run those at the output size. The bloom chain already has its own sizing
   (`smoke.cpp` `bloom_chain_size_check`, issue #307: its targets keep the console's size), which ties in with the
   fork's higher-resolution bloom goal.
3. **Upscaling needs two resolutions.** `resScale` scales every GX2 render target together. DLSS SR (Quality /
   Balanced / Performance) needs the scene targets at the render size and the post / HUD / output targets at the
   display size. That split does not exist yet.
4. **Texture mip bias.** With upscaling, textures must be sampled with bias log2(render / display) - 1 (NVIDIA's
   guide), else they look blurry. The translated shaders already carry a per-texture LOD bias
   (`gfx/area_sample.h`, `supportBuffer.texNLodBias`): a hook point exists.
5. **Jitter phase count.** NVIDIA: at least 8 x (display / render)^2 phases (8 for DLAA, ~18 at Quality, 32 at
   Performance). Upstream uses 8: fine for DLAA, too few for upscaling.
6. **Exposure / HDR.** The input is the game's LDR picture (A2B10G10R10 / RGBA8 / RGBA16F): DLSS's LDR mode with
   auto-exposure. Fine.
7. **Settings UI.** NVIDIA's naming rules: "NVIDIA DLSS", modes DLAA / Quality / Balanced / Performance / Ultra
   Performance, a "Frame Generation" toggle, Reflex shown with Frame Generation.

## Frame Generation
- **DLSS Frame Generation in the game** (Streamline): needs Reflex (Vulkan: `VK_NV_low_latency2`), full motion vectors,
  depth, the HUD-less picture and the UI separately, and a present path Streamline controls. NVIDIA's download page lists
  DX12 as the FG requirement; the Streamline repo's FG guide appears to cover Vulkan too: to be confirmed against the
  current SDK before planning.
- **Interaction with this game's modes:** FG multiplies presented frames from rendered ones; the true logic / frame
  interpolation pass structure already makes every presented frame. FG on top of true 120 would give 240+, but with
  camera-only motion vectors the generated frames would smear moving objects. Ordering: per-object motion vectors first.
- **No-integration option to try first:** NVIDIA Smooth Motion (driver-level frame generation, Vulkan supported on RTX
  50 series, switched on in the NVIDIA app per program). It needs no code; worth a look as a comparison point.
- **Reflex on its own** (no FG) is a latency win independent of DLSS: `VK_NV_low_latency2` sleep / markers in the
  present loop. This is the latency work noted in `hfr-world-first.md`.

## Licensing
The DLSS / RTX SDK licence forbids using the SDK in a way that subjects it to an open-source licence. This repository
is MPL-2.0, a file-level copyleft: fork code calling DLSS stays MPL, the SDK headers / DLLs stay NVIDIA's (MPL allows a
"Larger Work" with differently licensed files). Shipping the DLSS DLL (`nvngx_dlss.dll`) is allowed by NVIDIA's
redistribution terms (attribution required). Check the licence of the exact SDK release used before publishing builds.

## Suggested order
1. DLAA in the TAA slot (NGX / Streamline DLSS SR, render size = output size): replaces FSR 3 where an RTX GPU is present.
   Small, self-contained (a new `gfx/vulkan/dlss.cpp` beside `fsr3.cpp`).
2. Per-object motion vectors (removes ghosting for DLAA, FSR 3 and any future FG alike).
3. Split resolution + DLSS before post-processing + mip bias + more jitter phases: real upscaling, and the bloom work.
4. Reflex, then Frame Generation.

Sources: NVIDIA DLSS SR programming guide 310.x; Streamline (developer.nvidia.com/rtx/streamline, GitHub
NVIDIAGameWorks/Streamline); NVIDIA RTX SDKs licence (2023); Khronos `VK_NV_low_latency2`; NVIDIA Smooth Motion Vulkan
announcement.

## Code study: per-object motion vectors (2026-12-12)
Question: does the runtime's per-model history make object motion vectors practical? Findings, from code only.

**How a model's matrices reach the GPU (decomp fast build).** J3D shape draws are *described draws*
(`gx2/native_j3d_desc.h`, decomp `JSystem/J3DGraph/J3DNativeDesc.cpp`; on by default, `WWHD_NATIVE_J3D_DESC=2`). Each
draw reaches the render thread as `OP_J3D_DESC_DRAW` with its uniform blocks listed in a fixed order: **view, model
matrices, shape, material, extra** (stage, location, guest address, size). The blocks' bytes stay in guest memory where
the game wrote them; the renderer uploads them at draw time (`gfx/vulkan/draw.cpp` ~4060, buffer cache or the
submitted copy). Frame interpolation and true logic blend / align the joint matrices *before* the game fills these
blocks (`interp.cpp` viewCalc hook), so the blocks hold exactly what is drawn on that pass. Consequence: a copy of a
draw's blocks kept until the next presented frame *is* "where it was last frame", already correct for interpolated
passes. No game-side matrix bookkeeping is needed.

**Identity across frames (the main open question).** To find "this draw's blocks last frame" the render thread needs a
key that survives frames. The model block's address is `matrix buffer + size * element` (`element` = the model's ring
slot), so the address alone changes from frame to frame. Candidates: (a) one extra word in `OP_J3D_DESC_DRAW` with the
model's matrix-buffer base (a small change in the decomp's `J3DNativeDesc.cpp` plus the command format); (b) a key from
the description (desc id, mesh id) plus the block base without the ring offset, if the ring layout is visible render-side.
Either is small. Multiple copies of one model (several Bokoblins) differ by the matrix buffer, so (a) is the safe one.

**Writing the motion out (the shader side).** The translated shaders are Cemu GLSL with predictably named uniform blocks
(`UNIFORM_BUFFER_LAYOUT(...) uniform <Interface><i> { vec4 <var><i>[n]; }`), and the port already makes edited
variants of them with their own shader-key bits (depth clamp `shaders.cpp` 257, clip emulation, native-draw instance
inputs `draw.cpp` ~6640 with `native_replace_remapped`). A *motion variant* of a vertex shader: a copy of its main body as
a function that reads a second set of blocks (the previous frame's, bound at spare binding points) and returns only the
position; the compiler drops the rest. Because the whole vertex program runs again with the old uniforms, *any*
vertex-shader animation (skinning, grass and tree sway driven by a time uniform) gets correct motion, not just model
matrices. Text surgery on generated GLSL, but on regular output and following existing practice.

**Where to draw it.** The scene passes use dynamic rendering with attachments taken from the game's own render targets
(`draw.cpp` ~1598, `pipeline_recipe.cpp`). Adding a motion attachment to every scene pass touches pipelines and passes
throughout: invasive. Preferred: a separate **motion pass** at the TAA/DLSS point that re-issues the frame's moving
described draws (blocks changed since last frame) with the motion variant and a tiny pixel shader, depth test EQUAL
against the scene depth, into one RG16F target; everything else keeps the camera-only vectors the TAA already makes.
The stereo mode already re-issues draws with altered blocks (`draw.cpp` `eyeUniform`), a precedent for replaying a
draw with different uniforms.

**Jitter.** The view block carries the jittered projection (the HD projection offset); both frames' jitters are known
(`taa::Camera` jx / jy), so the pixel shader subtracts the jitter difference (DLSS wants unjittered vectors).

**Not covered by this path** (each its own, smaller task, or left camera-only): non-J3D native packets (sea grid,
grass / trees / flowers packets, particles, 3D lines, layout), CPU-written vertices (sail cloth). Particles and
transparent effects are usually left without vectors in any engine. The grass / tree packets use the same translated
shaders and could take the same variant once their instances have an identity.

**Sizing.** Medium-large, but no research blocker found:
1. draw identity (one word game-side + a render-side map of last frame's blocks): small;
2. motion variant of translated vertex shaders + motion pixel shader: medium, the riskiest part (generated-GLSL
   surgery; must refuse cleanly and fall back to camera-only for any shader it cannot transform);
3. motion pass (re-issue moving draws, depth EQUAL, merge with camera vectors): medium;
4. feed to FSR 3 / DLSS: trivial once 1-3 exist.
Unknowns needing a run (with permission): the share of visible moving geometry that is described J3D draws, the cost of
re-issuing them at 120 fps, and whether depth EQUAL matches bit-exactly with the variant (invariant position needed).
