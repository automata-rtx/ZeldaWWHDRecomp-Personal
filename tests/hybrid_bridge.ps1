# Production bridge execute, ride callback and guest layouts on synthetic meshes.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hybrid-bridge-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src='decomp/wwhd_src'
    $flags=@('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-ffp-contract=off',
             '-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    & $Compiler @flags -fsyntax-only "$src/d/actor/d_a_bridge.cpp" "$src/d/actor/d_a_bridge_exec.cpp"
    if ($LASTEXITCODE) { throw 'Bridge syntax failed' }
    $code=Get-Content "$src/d/actor/d_a_bridge.cpp" -Raw
    $start=$code.IndexOf('static inline bool bridge_swing_once(')
    $end=$code.IndexOf('/* 020DFE7C */')
    if ($start -lt 0 -or $end -le $start) { throw 'Missing bridge callback' }
    Set-Content "$out/ride.inc" $code.Substring($start,$end-$start) -Encoding utf8
    & $Compiler @flags -static -O2 -UNDEBUG "-I$out" tests/hybrid_bridge.cpp -o "$out/bridge.exe"
    if ($LASTEXITCODE) { throw 'Bridge fixture compile/link failed' }
    & "./$out/bridge.exe"
    if ($LASTEXITCODE) { throw 'Bridge checks failed' }
} finally { Pop-Location }
