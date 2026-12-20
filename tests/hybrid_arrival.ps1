# Offline. Keep the real player initialization handoff and exit checks, up to
# the point where the engine accepts a transfer.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
$PSNativeCommandUseErrorActionPreference=$false
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hybrid-arrival-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src='decomp/wwhd_src'
    $init=Get-Content "$src/d/actor/d_a_player_main_04b.cpp" -Raw
    $move=Get-Content "$src/d/actor/d_a_player_main_03.cpp" -Raw
    $dispatch=[regex]::Matches($init,'(?ms)^        u32 startMode = \(mParameters >> 12\) & 0xF;.*?^        \}\r?\n    \}')
    $init=[regex]::Matches($init,'(?ms)^static inline void lk_playerInitTail\(.*?(?=^    player->mNoResetFlg0 = flags)')
    $move=[regex]::Matches($move,'(?ms)^    s32 exitId = LinkMotionApi::getExitId\(.*?(?=^    setNoResetFlg1\(noResetFlg1\(\) \| LinkMotionConstants::daPyFlg1_UNK100000)')
    if ($dispatch.Count -ne 1 -or $init.Count -ne 1 -or $move.Count -ne 1) { throw 'Unable to isolate the shutter and exit code' }
    @($init[0].Value,'}','static void startPlayer(u32 b,u32 mParameters){',$dispatch[0].Value,
        'void daPy_lk_c::checkFallCode(){ unsigned gnd=0;',$move[0].Value,'}') |
        Set-Content "$out/door.inc" -Encoding utf8
    $flags=@('-std=c++20','-O2','-static','-UNDEBUG','-DGABI_GAME_BUILD=1','-DGABI_T60=1',"-I$out",'-Iruntime/include',
        '-isystem',"$src/include",'-isystem','decomp/tools/verify/include')
    & $Compiler @flags tests/hybrid_arrival.cpp -o "$out/test.exe"
    if($LASTEXITCODE){ throw 'Door fixture compilation failed' }
    & "./$out/test.exe"
    if($LASTEXITCODE){ throw 'Door arrival failed' }
    $result=& "./$out/test.exe" omit
    if($LASTEXITCODE -ne 1 -or $result -ne 'premature return'){ throw 'Door negative control failed' }
    Write-Output 'Rejected unguarded spawn on the return exit'
    $global:LASTEXITCODE=0
} finally { Pop-Location }
