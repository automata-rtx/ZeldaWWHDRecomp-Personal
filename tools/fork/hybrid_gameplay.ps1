# FORK: offline only. Run with pwsh -File tools/fork/hybrid_gameplay.ps1 [-NegativeControls]
param(
    [string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
    [switch]$NegativeControls
)
$ErrorActionPreference = 'Stop'

# Selected definitions have one-line signatures and a closing brace in
# column zero (or on the same line). Keep the original text and locations.
function Export-GameplayDefinitions([string]$File, [string[]]$Names) {
    $source = Get-Content -LiteralPath "decomp/wwhd_src/$File" -Raw -Encoding UTF8
    foreach ($name in $Names) {
        $symbol = [regex]::Escape($name)
        $pattern = "(?m)^(?:static )?(?:inline )?\w+ $symbol\([^\r\n;]*?\) \{(?:[^\r\n]*\}|[\s\S]*?^\})"
        $definitions = [regex]::Matches($source, $pattern)
        if ($definitions.Count -ne 1) { throw "Expected one definition of $name in $File" }
        $line = $source.Substring(0, $definitions[0].Index).Split("`n").Length
        "#line $line `"$File`""
        $definitions[0].Value
    }
}

Push-Location (Join-Path $PSScriptRoot '../..')
try {
    $out = 'build/hybrid_gameplay'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    & {
        Export-GameplayDefinitions 'include/d/actor/d_a_bk_t60.h' 'bk_t60_end'
        Export-GameplayDefinitions 'include/d/actor/d_a_tn_t60.h' 'tn_t60_xdecide'
        Export-GameplayDefinitions 'd/actor/d_a_tn.cpp' @('tn_beginCombatAttack','tn_combatRangeTransition')
        Export-GameplayDefinitions 'd/actor/d_a_swtact.cpp' @('daSwTact_c::getAnswer','daSwTact_c::_execute')
        Export-GameplayDefinitions 'JAZelAudio/JAIZelInst.cpp' @(
            'JAIZelInst::setBeat','JAIZelInst::cposNote','JAIZelInst::metronomePlay','JAIZelInst::judge')
        Export-GameplayDefinitions 'd/actor/d_a_player_main_07.cpp' @(
            'lk07_perFrame','lk07_tactMsgDecides','lk07_tactAmbientStep','lk07CounterLag','ppc_divwu_l',
            'lk07_tactWaitStsNegctrl','lk07_tactWaitSet','lk07_tactWaitHeldStatus',
            'daPy_lk_c::procTactWait','daPy_lk_c::procTactPlay')
    } | Set-Content -LiteralPath "$out/gameplay.inc" -Encoding UTF8

    & $Compiler -static -std=c++20 -ffp-contract=off -Wall -Wextra -Werror "-I$out" `
        -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tools/fork/hybrid_gameplay.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Gameplay test compilation failed' }
    # Isolate the decomp's opt-in regressions from the caller's environment.
    $controls = 'TACTMSG', 'TACTAMB', 'TACTWAITSTS'
    $start = [Diagnostics.ProcessStartInfo]::new((Resolve-Path "$out/check.exe").Path)
    $start.UseShellExecute = $false
    foreach ($key in $controls) { $start.EnvironmentVariables["WWHD_T60_${key}_NEGCTRL"] = '0' }
    $test = [Diagnostics.Process]::Start($start)
    $test.WaitForExit()
    if ($test.ExitCode) { throw 'Gameplay checks failed' }
    if ($NegativeControls) {
        $start.RedirectStandardError = $true
        foreach ($key in $controls) {
            $start.EnvironmentVariables["WWHD_T60_${key}_NEGCTRL"] = '1'
            $test = [Diagnostics.Process]::Start($start)
            $failure = $test.StandardError.ReadToEnd().Trim()
            $test.WaitForExit()
            if ($test.ExitCode -ne 1 -or $failure -notmatch 'step 2/2:') {
                throw "Expected a second-step failure for $key. $failure"
            }
            Write-Output "Detected $key regression as expected ($failure)"
            $start.EnvironmentVariables["WWHD_T60_${key}_NEGCTRL"] = '0'
        }
    }
} finally {
    Pop-Location
}
