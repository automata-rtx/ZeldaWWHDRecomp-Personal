# Fork: Windows dev build (decomp version)

Mirrors upstream's release pipeline (`.github/workflows/release.yml`, job `windows`, x86_64) on this machine, so the
dev install behaves like a real release built from our branch. Two scripts, both fork-owned:

| script | what |
|---|---|
| `tools/fork/build-windows.sh [runtime\|decomp\|package\|all]` | builds the runtime (`build/rel`), the decomp-version runtime parts (`build/rel-decomp`, `build/rel-decomp-fast`), packages a portable release (`build/dist/*.zip`) and unpacks it over the dev install (keeps its `data/`) |
| `tools/fork/setup-dev.sh [setup.py args]` | runs the release's own setup in the dev install: first time `--archive <.wua> --decomp`, afterwards `--repair` |

Run both from Git Bash at the repo root. Logs: `build/fork-*.log` (ignored by git).

## Locations

| what | where |
|---|---|
| toolchain (pinned llvm-mingw 20260922, Vulkan headers 1.4.363 + import lib, embeddable Python 3.14.8, CMake/Ninja venv) | `F:/DevelopmentProjects/wwhd-toolchain` (`WWHD_TC`) |
| the **one** dev install (release files + `data/`: extracted game, built game, saves, settings, shader caches) | `F:/DevelopmentProjects/WWHD-dev` (`WWHD_DEV`) |
| game source | the user's `.wua` in `F:/Games/WindWakerHD`, read in place, never copied (`WWHD_WUA`) |

Rules: only one dev install at a time; never copy the `.wua`; leave the user's own install in `F:/Games/WindWakerHD`
alone. Setup reuses the toolchain through `WWHD_TOOLCHAIN_DIR`, so `data/toolchain` stays empty.

## Iterating

- Runtime-only change (renderer, interpolation, overlay, input): `tools/fork/build-windows.sh` (incremental ninja),
  then `tools/fork/setup-dev.sh` (`--repair`: relinks the game against the new runtime; compiled game objects are
  reused from setup's object cache).
- Start the game: `F:/DevelopmentProjects/WWHD-dev/Wind Waker HD.exe`.
- The decompilation setup compiles comes from the release's pin (`decomp` submodule commit), downloaded by setup
  into `data/decomp-src` and checked by SHA-256. Edits to the local `decomp/` submodule are **not** picked up by
  this path; if we ever need decomp source changes, this doc must be extended (see `docs/decomp-build.md`).

## Notes

- `PATH` in bash must use `/f/...` paths (a `F:` colon breaks it); the script converts with `cygpath`.
- `package.py` needs ninja's kept response files (`-d keeprsp`) and takes `--decomp-fast-build` only together with
  `--decomp-build`, so both decomp variants are built.
- No shader template (upstream's is fetched with a deploy key in CI): shaders compile during play instead.
- The version string is `<latest tag>-fork.<commit>` and shows in Settings (F1) > About.
