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

## Incremental builds

`setup-dev.sh` enables `WWHD_FORK_DECL_CACHE=1`. The per-unit declaration
cache lives in `data/decomp-cache/decl-db`. `WWHD_DECOMP_BUILD_CACHE_MB`
defaults to 1024 in this script. Shared header changes can still invalidate
many units. Generation, rule analysis and linking still run. Local packages
omit the shader template, so new shaders can compile during play.

## Checks without gameplay

- Run `ctest --test-dir build/rel -R '^(area_sample|target_size|input_mapping|motion|t60)$' --output-on-failure`.
- Compile each `runtime/tools/fork/*_test.cpp` separately with C++20 and
  assertions enabled. Use `-Iruntime/src`. For `parity_test.cpp` and
  `camera_delta_test.cpp` also add
  `-Idecomp/wwhd_src/include -Idecomp/tools/verify/include`.
- See [bloom](bloom.md) and [gyro](controller-gyro.md) for the filter probe
  and virtual controller tests.
