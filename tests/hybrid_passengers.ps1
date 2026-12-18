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
    $enemy = Get-Content -Raw decomp/wwhd_src/include/c/c_damagereaction_carrier_t60.h
    $carry = Get-Content -Raw decomp/wwhd_src/include/d/t60_carry_step.h
    $enemy.Substring($enemy.IndexOf('namespace t60drCarrier {')) +
        [regex]::Match($carry,'(?ms)^static inline void riderHold\(.*?^\}').Value |
        Set-Content "$out/carrier.inc"
    # Exercise both Link decisions in order, with a controlled ground change
    # between the real pre-move read and the post-collision decision.
    $link = Get-Content -Raw decomp/wwhd_src/d/actor/d_a_player_main_04.cpp
    $readers = [regex]::Match($link,'(?ms)^static inline bool lk_hybridPhysicalCarrier\(.*?^static inline bool lk_t60CarrierUnconverted\(.*?^\}')
    $body = [regex]::Match($link,'(?ms)^    // FORK: retain the original ship check.*?^    (if \(t60::steps\(\) > 1.*?^    \}).*?^ +posMove\(\);.*?^    mAcch\.CrrPos\(.*?^    // FORK: final support.*?\n(    if \(fork60::mode\(\) == 1.*?t60_hold30_request\(mBsPcId\);)')
    if (!$readers.Success -or !$body.Success) { throw 'Link support path missing or out of order' }
    @($readers.Value, 'static void linkMove(bool before, bool after, bool climbCarry=false) {',
      'dBgS_Acch mAcch; mAcch.ground=before; u32 b=100, mBsPcId=42;',
      $body.Groups[1].Value,'mAcch.ground=after;', $body.Groups[2].Value, '}') |
      Set-Content "$out/link_support.inc"
    & $Compiler @flags -static tests/hybrid_carrier_policy.cpp -o "$out/riders.exe"
    if ($LASTEXITCODE) { throw 'Rider policy compile failed' }
    & "./$out/riders.exe"
    if ($LASTEXITCODE) { throw 'Rider checks failed' }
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
