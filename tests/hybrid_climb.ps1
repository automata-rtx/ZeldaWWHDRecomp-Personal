# Offline only. No guest image or game executable.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-climb'
    New-Item -ItemType Directory -Force $out | Out-Null
    $src = 'decomp/wwhd_src'
    $actor = "$src/d/actor/d_a_player_main_06.cpp"
    $code = Get-Content $actor -Raw
    function Export-ClimbBranch([string]$pattern) {
        $match = [regex]::Matches($code, "(?ms)$pattern")
        if ($match.Count -ne 1) { throw "Could not isolate $pattern" }
        $match[0].Value
    }
    & {
        Export-ClimbBranch '^static bool saveClimbContact\(.*?^\}'
        foreach ($name in 'setMoveBGCorrectClimb','checkBgClimbMove','checkNotCrawlStand','procHangClimb_init',
                          'procHangClimb','procClimbMoveUpDown','procClimbMoveSide') {
            Export-ClimbBranch "^(?:void|BOOL) daPy_lk_c::$name\([^,\r\n]*?\) \{.*?^\}"
        }
    } | Set-Content "$out/climb.inc" -Encoding UTF8
    $code = Get-Content "$src/d/d_bg_s.cpp" -Raw
    Export-ClimbBranch '^extern "C" [^\r\n]*unsigned wwhd_fork_climb\(.*?^\}' |
        Set-Content "$out/passenger.inc" -Encoding UTF8
    $code = Get-Content "$src/d/actor/d_a_player_main_03.cpp" -Raw
    Export-ClimbBranch '^    m = mRootMoveMode;\s+    mStts\.m_cc_move\.x = .*?^\}' |
        Set-Content "$out/root.inc" -Encoding UTF8
    $code = Get-Content "$src/J3DAnimation.cpp" -Raw
    # The player layout declares this controller without its update member.
    (Export-ClimbBranch '^namespace j3d_t60 \{.*?^void J3DFrameCtrl::update\(\) \{.*?^\}') -replace 'void J3DFrameCtrl::update','void Playback::update' |
        Set-Content "$out/play.inc" -Encoding UTF8
    $code = Get-Content runtime/src/mods/climb.cpp -Raw
    & {
        Export-ClimbBranch '^constexpr uint32_t kCurProc .*?^bool is_hang.*?$'
        Export-ClimbBranch '^constexpr float kIdleDrain .*?^std::atomic<bool> g_exhausted.*?$'
        'static void charge(unsigned self) {'
        Export-ClimbBranch '^#if WWHD_DECOMP\s+    const bool split = .*?^\}'
    } | Set-Content "$out/charge.inc" -Encoding UTF8
    $flags = @('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-isystem',"$src/include",
               '-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    & $Compiler @flags -fsyntax-only $actor
    if ($LASTEXITCODE) { throw 'Climb actor syntax failed' }
    & $Compiler @flags -O2 -static -ffp-contract=off -UNDEBUG -Wall -Wextra -Werror "-I$out" -Iruntime/src tests/hybrid_climb.cpp -o "$out/climb.exe"
    if ($LASTEXITCODE) { throw 'Climb fixture compilation failed' }
    & "./$out/climb.exe"
    if ($LASTEXITCODE) { throw 'Climb fixture failed' }
} finally {
    Pop-Location
}
