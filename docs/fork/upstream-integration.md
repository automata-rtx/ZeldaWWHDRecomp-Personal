# Upstream integration

## Promoted December 20, 2026

The former upstream test build is now the baseline on both `main` branches.
The parent merged `upstream/devel` at `1c524a4a` and the game fork merged
`upstream/main` at `4ab2a98`. The promoted game commit
[`05a3dcf`](https://github.com/automata-rtx/wwhd/commit/05a3dcf6a9cf371164d56fbf34c99f5a9c6c6746)
matches the local source snapshot `962d94077d5a`. The installed launcher
still reports its pre-commit build label `local-hybrid-17d8c596`.

Playtesting confirmed the Dragon Roost Cavern fixes and the Forbidden
Woods Deku Leaf crash fix. The [desktop build](build.md#desktop-build)
keeps that installation in place. The previous development pair was
parent `4ac6ef35` with game code `86416d8`.

## What to preserve on the next merge

- Keep nightly schedules and branch-push builds disabled. Use **Actions → Run workflow**
  for manual builds. Pull requests still run checks, including after updates.
  Only `v*` tag pushes trigger the release workflow automatically.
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

## Playtest checklist for future merges

Include the [two-step checks](hybrid-60.md#two-step-checks),
[Dragon Roost Cavern](hybrid-60.md#dragon-roost-cavern) and the
[Deku Leaf gust](hybrid-60.md#deku-leaf-gust).

1. Compare the same scene at 120 fps with Hybrid, recording worker on and
   replay off. Check camera reversals, a quick tap, aiming and a room change.
2. Try side hops, backflips and jump attacks on level ground and slopes.
   Open the dungeon map with a boss marker.
3. Toggle F8 on Link and an enemy, then highlight materials. Compare 3× bloom
   through a fence, AO strength and depth of field. Change resolution and
   switch back. Old AA Off loads as Original to preserve the previous image.
4. Verify controls after closing F1, Hybrid cap after restarting and Hero
   Mode on a test save. Compare frame times only after shader warmup.
5. Compare [precision gyro and FOV scaling](controller-gyro.md#telescope-and-picto-box)
   separately. Check the telescope at sea and the framing of a saved pictograph.

Offline checks cannot establish live visuals, combat feel or CPU savings.
