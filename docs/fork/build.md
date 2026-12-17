# Windows decomp build

Use Git Bash at the repository root. The scripts expect a prepared toolchain
and one development install. Set these variables to override the defaults.

| Variable | Default or required contents |
|---|---|
| `WWHD_TC` | `F:/DevelopmentProjects/wwhd-toolchain` with `llvm-mingw-20260922-ucrt-x86_64`, `vulkan/include`, `vulkan/libvulkan-1.a`, `dl/python-embed.zip` and a `venv` with CMake and Ninja |
| `WWHD_DEV` | `F:/DevelopmentProjects/WWHD-dev`. Keep this separate from the release install. |
| `WWHD_WUA` | Path to the existing game archive. First setup reads it in place. |

## Build and update

```bash
# First checkout or after pulling a new submodule pin
git submodule update --init decomp

# Initial build and subsequent runtime changes
bash tools/fork/build-windows.sh all
bash tools/fork/setup-dev.sh
```

The first script builds the regular runtime and both decomp variants,
packages them in `build/dist` and replaces the release files in `WWHD_DEV`.
It preserves `data/`. Setup extracts the game on first use and runs
`--repair` on later builds. It relinks without launching the game or changing
shortcuts. The desktop shortcut should target `Wind Waker HD.exe` in `WWHD_DEV`.

For **decomp edits**, commit inside `decomp/` first. Packaging requires a clean
checkout and pins its HEAD. Between the two build commands, run
`python tools/fork/seed-decomp-src.py . "${WWHD_DEV:-F:/DevelopmentProjects/WWHD-dev}"`
to populate `data/decomp-src` from Git and verify its digest without a download.
Push that commit before publishing the updated parent pointer.

For **local testing with uncommitted game code**, build the same three runtime
targets, then run `python -B tools/fork/local-package.py` from the repo root
instead of the release package step. Run `bash tools/fork/setup-dev.sh`
afterwards. This requires an existing dev install. It verifies a local source
snapshot by content hash. Its pin has no download URL and cannot be distributed.

## Incremental builds

`setup-dev.sh` enables `WWHD_FORK_DECL_CACHE=1`. The per-unit declaration
cache lives in `data/decomp-cache/decl-db`. `WWHD_DECOMP_BUILD_CACHE_MB`
defaults to 1024 in this script. Shared header changes can still invalidate
many units. Generation, rule analysis and linking still run. Local packages
omit the shader template, so new shaders can compile during play.

## Checks without gameplay

- Run `ctest --test-dir build/rel -R '^(area_sample|target_size|input_mapping|motion|t60)$' --output-on-failure`.
- Compile each `runtime/tools/fork/*_test.cpp` separately with C++20 and
  assertions enabled. Use `-Iruntime/src -Iruntime/include` plus
  `-Idecomp/wwhd_src/include -Idecomp/tools/verify/include`. Link
  `hybrid_clock_test.cpp` with `runtime/src/t60/t60.cpp` and
  `runtime/src/t60/t60_camera_input.cpp`.
- On Windows, `pwsh -File tools/fork/hybrid-check.ps1` runs these checks,
  the [Hybrid 60](hybrid-60.md) gameplay harnesses, scenario verifier
  tests in both repos and the source audit. Use matching working trees.
  The script takes optional `-Compiler`, `-Python` and `-CTest` paths.
  If a Windows Python launcher fails, pass a working interpreter and
  point `-CTest` directly at `venv/Lib/site-packages/cmake/data/bin/ctest.exe`
  in the toolchain.
  For [Hybrid acceptance](hybrid-60.md#what-counts-as-correct), check
  uninterrupted motion and timing at common times and the intervening
  simulation steps. A passing run alone cannot justify drift or a changed
  outcome. Trace the latter to a proven, more precise interaction.
- See [bloom](bloom.md) and [gyro](controller-gyro.md) for the filter probe
  and virtual controller tests.
