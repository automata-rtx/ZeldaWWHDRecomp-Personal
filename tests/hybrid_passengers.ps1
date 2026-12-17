# FORK: compile only the observation and query functions against host doubles.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out='build/hybrid-passengers'
    New-Item -ItemType Directory -Force $out | Out-Null
    $src=Get-Content -Raw decomp/wwhd_src/d/d_bg_s.cpp
    $begin=$src.IndexOf('extern "C" __attribute__((visibility("default"))) unsigned wwhd_fork_passengers')
    $end=$src.IndexOf('/* 024EFC54 */')
    if ($begin -lt 0 -or $end -lt $begin) { throw 'Check callback extraction' }
    Set-Content "$out/ride.inc" ("#if defined(GABI_GAME_BUILD) && GABI_T60`nstatic fork60::passengers::History passengerHistory;`n"+$src.Substring($begin,$end-$begin))
    $attach=$src.IndexOf('extern "C" __attribute__((visibility("default"))) void wwhd_fork_attach')
    $end=$src.IndexOf('/* 024EF968 */')
    Set-Content "$out/move.inc" ("#if GABI_T60`n"+$src.Substring($attach,$end-$attach))
    & $Compiler -std=c++20 -DGABI_GAME_BUILD=1 -DGABI_T60=1 -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include -isystem runtime/include -fsyntax-only decomp/wwhd_src/d/d_bg_s.cpp decomp/wwhd_src/d/actor/d_a_hookshot.cpp
    if ($LASTEXITCODE) { throw 'Attachment syntax failed' }
    $flags=@('-std=c++17','-Wall','-Werror','-Wno-comment','-fvisibility=hidden','-DGABI_GAME_BUILD=1','-DGABI_T60=1',
        '-Idecomp/wwhd_src/include','-Idecomp/tools/verify/include',"-I$out")
    & $Compiler @flags -DOBSERVER -c tests/hybrid_passengers.cpp -o "$out/observer.o"
    if ($LASTEXITCODE) { throw 'Observer compile failed' }
    & $Compiler @flags -static tests/hybrid_passengers.cpp "$out/observer.o" -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Passenger query link failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Passenger checks failed' }
    & $Compiler @flags -static decomp/tools/verify/hybrid_carrier_motion_test.cpp -o "$out/carrier-motion.exe"
    if ($LASTEXITCODE) { throw 'Carrier motion compile failed' }
    & "./$out/carrier-motion.exe"
    if ($LASTEXITCODE) { throw 'Carrier motion checks failed' }
} finally { Pop-Location }
