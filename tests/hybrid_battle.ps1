# Isolated Link procedures and movement. No game executable or assets.
param(
    [string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
    [switch]$NegativeControls
)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-battle'
    New-Item -ItemType Directory -Force $out | Out-Null
    function Export-BattleCode($unit, $pattern) {
        $source = Get-Content -Raw "decomp/wwhd_src/d/actor/d_a_player_main_$unit.cpp"
        $found = [regex]::Matches($source, "(?ms)$pattern")
        if ($found.Count -ne 1) { throw "Cannot isolate $pattern in $unit" }
        $found[0].Value
    }
    & {
        'void BattleFixture::move() { const float dt = t60::dt();'
        Export-BattleCode '03' '^    f32 oldY = speed.y;\s+f32 sy;.*?^        current.pos.z = q\[2\];'
        '    } mOldSpeed.copy(speed); }'
        foreach ($proc in 'procBtJump','procBtJumpCut_init','procBtJumpCut','procBtRollCut_init','procBtRollCut','procBtVerticalJump','procBtVerticalJumpCut_init') {
            Export-BattleCode '07' "^BOOL daPy_lk_c::$proc\(.*?^\}"
        }
        Export-BattleCode '08' '^static inline bool lk_checkParry\(.*?^\}'
        Export-BattleCode '08' '^BOOL daPy_lk_c::procCutExMJ\(.*?^\}'
    } | Set-Content -Encoding UTF8 "$out/battle.inc"
    & $Compiler -static -std=c++20 -O2 -UNDEBUG -ffp-contract=off -Wall -Wextra -Werror "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_battle.cpp -o "$out/battle.exe"
    if ($LASTEXITCODE) { throw 'Battle compilation failed' }
    & "./$out/battle.exe"
    if ($LASTEXITCODE) { throw 'Battle checks failed' }
    if ($NegativeControls) {
        $controls = [ordered]@{
            early = 'p->gravity == (due ? a.nextG : a.g)'
            late = 'p->gravity == (due ? a.nextG : a.g)'
            lost = 'p->gravity == (due ? a.nextG : a.g)'
            rewind = 'p->current.pos.z == z'
        }
        foreach ($key in $controls.Keys) {
            $start = [Diagnostics.ProcessStartInfo]::new((Resolve-Path "$out/battle.exe").Path, $key)
            $start.UseShellExecute = $false
            $start.RedirectStandardError = $true
            $test = [Diagnostics.Process]::Start($start)
            $failure = $test.StandardError.ReadToEnd().Trim()
            $test.WaitForExit()
            if ($test.ExitCode -ne 1 -or $failure -ne ('Failed: ' + $controls[$key])) {
                throw "Unexpected $key control result. $failure"
            }
            Write-Output "Detected $key regression"
        }
    }
} finally {
    Pop-Location
}
