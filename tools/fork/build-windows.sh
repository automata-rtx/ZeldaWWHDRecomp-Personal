#!/usr/bin/env bash
# Fork: local Windows build that mirrors upstream's release workflow (.github/workflows/release.yml, job "windows",
# x86_64): the pinned llvm-mingw, the runtime against placeholder guest code, the decomp-version runtime parts (plain
# and fast mode), then a portable release folder. Setup (tools/fork/setup-dev.sh) builds the game into that folder from the .wua.
#
# Usage (Git Bash): tools/fork/build-windows.sh [runtime|decomp|package|all]   (default: all)
# Env: WWHD_TC   toolchain folder (default F:/DevelopmentProjects/wwhd-toolchain; see docs/fork/build.md)
#      WWHD_DEV  dev install folder the package is unpacked into (default F:/DevelopmentProjects/WWHD-upstream)
set -euo pipefail
cd "$(dirname "$0")/../.."
ROOT="$(pwd -W 2>/dev/null || pwd)"
TC="${WWHD_TC:-F:/DevelopmentProjects/wwhd-toolchain}"
DEV="${WWHD_DEV:-F:/DevelopmentProjects/WWHD-upstream}"
LLVM="$TC/llvm-mingw-20260922-ucrt-x86_64"
TRIPLE=x86_64-w64-mingw32
VERSION="$(git describe --tags --abbrev=0 2>/dev/null || echo v0.0.0)-fork.$(git rev-parse --short HEAD)"
export PATH="$(cygpath -u "$TC/venv/Scripts"):$(cygpath -u "$LLVM/bin"):$PATH"

common=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DWWHD_VERSION="$VERSION"
  -DCMAKE_C_COMPILER="$LLVM/bin/$TRIPLE-clang.exe" -DCMAKE_CXX_COMPILER="$LLVM/bin/$TRIPLE-clang++.exe"
  -DCMAKE_RC_COMPILER="$LLVM/bin/$TRIPLE-windres.exe" -DCMAKE_EXE_LINKER_FLAGS=-static -DWWHD_BUNDLED_DEPS=ON
  -DVulkan_INCLUDE_DIR="$TC/vulkan/include" -DVulkan_LIBRARY="$TC/vulkan/libvulkan-1.a")

# Regenerate after a branch switch or new hook. Leave identical files alone
# so the generated headers don't force a full rebuild.
refresh_stubs() {
  local out="$1" file
  shift
  mkdir -p "$out"
  python tools/recomp/stubgen.py "$out.next" "$@"
  for file in "$out.next"/*; do
    if ! cmp -s "$file" "$out/${file##*/}"; then
      cp "$file" "$out/"
    fi
  done
}

runtime() {
  refresh_stubs build/gen-stub
  cmake -S . -B build/rel "${common[@]}" -DGEN_DIR="$ROOT/build/gen-stub" -DWWHD_SETUP_GUI=ON -DWWHD_RANDO=ON
  ninja -C build/rel -d keeprsp
}

decomp() {
  : > build/no-decomp-units.txt
  refresh_stubs build/gen-stub-decomp --decomp-hooks build/no-decomp-units.txt
  # package.py takes the fast build only together with the plain one (as the release job builds both)
  for fast in OFF ON; do
    dir=build/rel-decomp; [ $fast = ON ] && dir=build/rel-decomp-fast
    cmake -S . -B "$dir" "${common[@]}" -DGEN_DIR="$ROOT/build/gen-stub-decomp" \
      -DWWHD_DECOMP=ON -DWWHD_DECOMP_RUNTIME_ONLY=ON -DWWHD_DECOMP_FAST=$fast
    ninja -C "$dir" -d keeprsp wwhd
  done
}

package() {
  rm -rf build/dist
  python tools/release/package.py --build build/rel --platform windows-x86_64 --version "$VERSION" \
    --out build/dist --toolchain llvm-mingw-20260922 --setup-gui build/rel/wwhd-setup.exe \
    --decomp-build build/rel-decomp --decomp-fast-build build/rel-decomp-fast --windows-python "$TC/dl/python-embed.zip" \
    --runtime-file build/rel/SDL3.dll --runtime-file build/rel/libusb-1.0.dll
  # unpack over the dev install: replaces the release's own files, keeps data/ (game, saves, caches)
  zip="$(ls build/dist/*.zip | head -1)"
  mkdir -p "$DEV"
  python -I -c "import sys, zipfile; z=zipfile.ZipFile(sys.argv[1]); top=z.namelist()[0].split('/')[0]
import os, shutil
for n in z.namelist():
    rel=n[len(top)+1:]
    if not rel or n.endswith('/'): continue
    out=os.path.join(sys.argv[2], rel); os.makedirs(os.path.dirname(out), exist_ok=True)
    with z.open(n) as s, open(out,'wb') as d: shutil.copyfileobj(s,d)" "$zip" "$DEV"
  echo "package unpacked into $DEV ($VERSION)"
}

case "${1:-all}" in
  runtime) runtime ;; decomp) decomp ;; package) package ;;
  all) runtime; decomp; package ;;
  *) echo "usage: $0 [runtime|decomp|package|all]"; exit 2 ;;
esac
