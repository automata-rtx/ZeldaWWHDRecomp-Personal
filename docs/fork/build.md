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

# Initial build and updates with the decomp changes committed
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

For **local testing with uncommitted game code**, close the game and use the
existing development install. Packaging needs Ninja on the calling shell's
path. From Git Bash at the repository root, run

```bash
export PATH="$(cygpath -u "${WWHD_TC:-F:/DevelopmentProjects/wwhd-toolchain}/venv/Scripts"):$PATH"
test -f "${WWHD_DEV:-F:/DevelopmentProjects/WWHD-dev}/data/install.json" &&
bash tools/fork/build-windows.sh runtime &&
bash tools/fork/build-windows.sh decomp &&
python -B tools/fork/local-package.py &&
bash tools/fork/setup-dev.sh
```

`local-package.py` stages the game sources, including new non-ignored
headers, under `data/decomp-src`. Its content hash pins the SDK locally.
The launcher's version uses the parent Git commit and can stay the same
across edits. Match the source revision printed by packaging to setup's
revision and check that the repair finished building `data/bin/wwhd-decomp.exe`.
The local SDK has no download URL and cannot be distributed.

## Isolated comparison build

The authorized second installation is `F:/DevelopmentProjects/WWHD-upstream`.
Export `WWHD_DEV=F:/DevelopmentProjects/WWHD-upstream` **before** the local
build commands above. Use the same directory for every update. Its desktop
shortcut is **Wind Waker HD (upstream test)**. Keep saves and caches local.

For initial staging only, omit the install.json check and pass `--fresh` to
`local-package.py`. This requires an explicit, nonexistent destination.
Run `setup-dev.sh` with the same variable exported. It reads the archive
in place. Keep the normal one-install rule outside this comparison.

## Incremental builds

Both runtime targets refresh generated stubs when hooks change. Comparing
generated files before copying avoids unnecessary recompilation.

`setup-dev.sh` enables `WWHD_FORK_DECL_CACHE=1`. The per-unit declaration
cache lives in `data/decomp-cache/decl-db`. `WWHD_DECOMP_BUILD_CACHE_MB`
defaults to 1024 in this script. Shared header changes can still invalidate
many units. Generation, declaration checks, rule analysis and linking can
still take time even when translation reuses the installed game code.
Local packages omit the shader template, so new shaders can compile during play.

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
