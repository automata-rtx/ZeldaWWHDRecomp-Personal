#!/usr/bin/env bash
# Fork: build the game (decomp version) into the ONE dev install from the user's .wua, read where it is (never
# copied). Run after tools/fork/build-windows.sh has unpacked the release folder into $WWHD_DEV.
# The first run extracts the game into $WWHD_DEV/data/game and builds everything (long; decomp fast mode ~40+ min);
# later runs pass --repair (rebuild the game code from the installed game files, object cache reused).
#
# Usage (Git Bash): tools/fork/setup-dev.sh [extra setup.py args]
# Env: WWHD_TC, WWHD_DEV as in build-windows.sh; WWHD_WUA the .wua (default below)
set -euo pipefail
TC="${WWHD_TC:-F:/DevelopmentProjects/wwhd-toolchain}"
DEV="${WWHD_DEV:-F:/DevelopmentProjects/WWHD-upstream}"
WUA="${WWHD_WUA:-F:/Games/WindWakerHD/Legend of Zelda, The - The Wind Waker HD (USA, Asia) (En,Fr,Es).wua}"
# reuse the pinned compiler already unpacked for the runtime build instead of a second download into data/toolchain
export WWHD_TOOLCHAIN_DIR="$TC/llvm-mingw-20260922-ucrt-x86_64"
export WWHD_SETUP_NONINTERACTIVE=1
# the declaration table's per-unit cache in the dev install (tools/installer/decomp_setup.py fork_decl_cache)
export WWHD_FORK_DECL_CACHE=1
export WWHD_DECOMP_BUILD_CACHE_MB="${WWHD_DECOMP_BUILD_CACHE_MB:-1024}"  # its size cap

cd "$DEV"
args=(--decomp --yes --no-launch --no-shortcuts)
if [ -f data/install.json ]; then args+=(--repair); else args+=(--archive "$WUA"); fi
"./Wind Waker HD.exe" --console-setup "${args[@]}" "$@"
