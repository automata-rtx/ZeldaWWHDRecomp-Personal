# Compile the launch path in memory with a level floor and no game services.
param(
    [string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
    [switch]$NegativeControls
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$exe = Join-Path ([IO.Path]::GetTempPath()) "fork-jump-$([guid]::NewGuid()).exe"
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    function Get-JumpCode($unit, $pattern) {
        $source = Get-Content -Raw "decomp/wwhd_src/d/actor/d_a_player_main_$unit.cpp"
        $part = [regex]::Matches($source, "(?ms)$pattern")
        if ($part.Count -ne 1) { throw "Cannot isolate $pattern in player $unit" }
        $part[0].Value
    }
    $code = & {
        'BOOL daPy_lk_c::commonProcInit(int proc) {'
        Get-JumpCode '01' '^    lkT60Bg::procEntered\(.*?;'
        Get-JumpCode '01' '^    mCurProc = proc;'
        '    return TRUE; }'
        Get-JumpCode '03' '^static inline void forkDodgeRemainder\(.*?^static inline void forkNoteHop\(.*?^\}'
        Get-JumpCode '03' '^BOOL daPy_lk_c::procSideStep_init\(.*?^\}'
        Get-JumpCode '03' '^BOOL daPy_lk_c::procBackJump_init\(.*?^\}'
        'BOOL daPy_lk_c::procJumpCut_init(int param_0) {'
        Get-JumpCode '02' '^    commonProcInit\(player02tail::daPyProc_JUMP_CUT_e\);.*?^    current.angle.y = shape_angle.y;'
        '    return TRUE; }'
        'void daPy_lk_c::posMoveFromFootPos() { const float dt = t60::dt();'
        Get-JumpCode '03' '^    f32 oldY = speed.y;.*?^        current.pos.z = q\[2\];'
        '    } }'
        Get-JumpCode '04' '^static inline u32 lk_fbits\(.*?^\}'
        'BOOL daPy_lk_c::execute() {'
        # Keep dispatch and bodyPos in source order. Skip crawl and carrier services.
        Get-JumpCode '04' '^    u32 sp14z, sp14x, sp14y;.*?(?=^    if \(!lkT60Crawl_moveSkip)'
        '    posMoveFromFootPos();'
        Get-JumpCode '04' '^    mOldSpeed.copy\(speed\);.*?(?=^    mAcch.CrrPos\()'
        '    checkFloor(this);'
        Get-JumpCode '04' '(?<=    mAcch.CrrPos\(dComIfG_Bgsp\(\)\);).*?(?=^    if \(fork60::mode\(\))'
        Get-JumpCode '04' '^    lkT60Land::stepEnd\(.*?;'
        '    return TRUE; }'
    }
    $fixture = Get-Content -Raw "$PSScriptRoot/fork_jump_merge.cpp"
    $fixture.Replace('#include "jump.inc"', ($code -join [Environment]::NewLine)) |
        & $Compiler -x c++ - -std=c++20 -static -O2 -UNDEBUG -ffp-contract=off -Itests -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include -o $exe
    if ($LASTEXITCODE) { throw 'Jump merge compilation failed' }
    if ($NegativeControls) {
        foreach ($fault in 'whole','half','delayed','stale') {
            & $exe $fault
            if ($LASTEXITCODE -ne 3) { throw "Jump timing control $fault returned $LASTEXITCODE" }
        }
    }
    & $exe
    if ($LASTEXITCODE) { throw "Jump merge fixture failed ($LASTEXITCODE)" }
} finally {
    Pop-Location
    if (Test-Path -LiteralPath $exe) { Remove-Item -LiteralPath $exe }
}
