# Upstream comparison

`codex/upstream-integration` starts from parent `4ac6ef35` and game code
`86416d8`. It merges `upstream/devel` at `1c524a4a` and the decomp's
`upstream/main` at `4ab2a98`. The parent pins the merged fork at `0562bb2`.
Keep the [comparison install](build.md#isolated-comparison-build) separate.

## What to preserve on the next merge

- Build Vulkan's uniform plan **after** character lighting extends the block.
  Upload the two extra vectors on both packing paths. Check lighting mode
  before a shader cache hit or alias. Keep AO before snapshot lookup and
  the descriptor lifetime guard from #1091. Bloom stays at 3× independently
  of the main resolution.
- Legacy True logic uses #1072's launch correction. A late Hybrid launch
  retains the first half of the approach and uses only the remaining time.
  The dungeon map forwards the draw argument to the skull icon delegate.
- Keep Hybrid visible in the in-game frame rate list. F1 controls its cap.
  The controller queue follows background controller permissions. Remote gyro
  drops pending turns on input capture. Windows has no remote GamePad host.

## Verification

`tools/fork/hybrid-check.ps1` includes both merge fixtures. The shader fixture
compares the bytes submitted for original, replacement and rewritten shaders.
The jump fixture checks 50 launches on a simulated flat floor and rejects four
deliberate errors. The separate legacy hop checker refuses Hybrid and incomplete
phase evidence. Its offline tests mock the game process.

For Windows LLVM-MinGW, set `CCC_OVERRIDE_OPTIONS=+-static` for the extra
Vulkan GamePad backdrop test so its temporary executables carry their runtime.
Use the [Hybrid acceptance policy](hybrid-60.md#what-counts-as-correct).

## Playtest before promotion

1. Compare the same scene at 120 fps with Hybrid, recording worker on and
   replay off. Check camera reversals, a quick tap, aiming and a room change.
2. Try side hops, backflips and jump attacks on level ground and slopes.
   Open the dungeon map with a boss marker.
3. Toggle F8 on Link and an enemy, then highlight materials. Compare 3× bloom
   through a fence, AO strength and depth of field. Change resolution and
   switch back. Old AA Off loads as Original to preserve the previous image.
4. Verify controls after closing F1, Hybrid cap after restarting and Hero
   Mode on a test save. Compare frame times only after shader warmup.

Offline checks cannot establish live visuals, combat feel or CPU savings.
