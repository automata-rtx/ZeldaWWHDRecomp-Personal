# 3× bloom

Use **F1 → Graphics → Effects → 3x bloom resolution** on Vulkan.
The switch defaults on and saves as `fork.bloom3x`. Off restores the
original bloom chain. Keep **Bloom strength** at 100% when comparing.
Zero disables the glow in either mode.

Each bloom level triples in width and height independently of scene
resolution. A bright gap behind a fence can straddle different bloom cells
as the camera moves. This changes how much light passes the brightness
threshold. Increasing resolution alone can also produce stripes because
the original blur skips pixels on the larger grid.

## Implementation

- `runtime/src/fork/bloom.h` waits for the extract and both blur programs.
  Vulkan applies a change at a frame boundary. The menu reports missing
  passes or incompatible shaders. Unsupported layouts and replacements
  retain original sizing.
- In `gfx/vulkan/surfaces.cpp` only bloom currently claims
  `TargetSize::Console`. Recheck that assumption on upstream merges.
  Helpers can renew a claim. Existing target retirement handles resizing.
- `fork/bloom_shader.h` validates translated fetches. The extract
  (`3a8d0f3808f1501b`) integrates fractional coverage separately for
  colour and the second input before the game's brightness math. Both
  blur programs (`4657565560d951b7`, `4102408f288aaa94`) use a denser,
  normalized version of the original Pascal row 12 filter. Paired reads
  preserve the radius without leaving gaps.
- `gfx/vulkan/draw.cpp` selects the enlarged path with a negative unit-zero
  texture scale in the private Vulkan upload. Both branches share a shader.
  Check `[bloom]` in `wwhd.log` for the active mode and each stage's actual
  input and target sizes.

## Verification

`python tools/fork/bloom-probe.py` compares the filter profile and a
moving white slit. In the synthetic two-pixel case, centre glow variation
fell from 66% to 4%. The one-pixel case still fluctuates. These measurements
cover one level under controlled conditions.

`runtime/tools/fork/bloom_test.cpp` checks switching, fallback and shader
selection. The Vulkan smoke test exercises resizing and helper reuse after
idle frames. Offline checks compiled 192 shader variants and compared
3,072 GPU samples with CPU integration. Maximum absolute error was below
0.0011 on a 0–1 scale.

**Gameplay validation remains open.** Pan slowly past a fence or wall
opening and compare both modes from the same angle. Check tiny lights,
stripes, halo width and frame time. Repeat after closing the pause menu,
changing scenes and restarting to verify persistence.
