# FORK: offline only. -LegacyMessageOrder selects the compatibility fixture.
# -NegativeControls applies to the selected checks.
param(
    [string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
    [switch]$NegativeControls,
    [switch]$LegacyMessageOrder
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
    $out = if ($LegacyMessageOrder) { 'build/hybrid_gameplay_legacy' } else { 'build/hybrid_gameplay' }
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    & {
        Export-GameplayDefinitions 'include/d/actor/d_a_bk_t60.h' @('bk_t60_first','bk_t60_end')
        Export-GameplayDefinitions 'include/d/actor/d_a_tn_t60.h' 'tn_t60_xdecide'
        Export-GameplayDefinitions 'd/actor/d_a_tn.cpp' @('decrementShort','tn_beginCombatAttack','tn_combatRangeTransition')
        Export-GameplayDefinitions 'd/actor/d_a_swtact.cpp' @('daSwTact_c::getAnswer','daSwTact_c::_execute')
        Export-GameplayDefinitions 'd/actor/d_a_player_main_08.cpp' 'daPy_lk_c::getTactMusic'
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
    $start = [Diagnostics.ProcessStartInfo]::new((Resolve-Path "$out/check.exe").Path)
    $start.UseShellExecute = $false
    foreach ($key in 'TACTAMB', 'TACTWAITSTS', 'TACTMSG') {
        $start.EnvironmentVariables["WWHD_T60_${key}_NEGCTRL"] = '0'
    }
    if ($LegacyMessageOrder) {
        $start.ArgumentList.Add('--legacy-message-order')
        $controls = @{ TACTMSG = 'cutSample == 5 * steps + 1' }
    } else {
        $controls = [ordered]@{
            TACTAMB = 'tact.ambientFrame == l_frameCounter'
            TACTWAITSTS = 'tact.button == 7'
            BEAT = 'beat.sample == expected'
            ARM = 'std::abs(frame - expected) <= tolerance'
            MELODY = 'tact.melodySample == (elapsed < 3 ? 0 : 3 * steps)'
            NOMSG = 'tact.cuts == (now >= firstSample(5))'
            COMBAT = 'combat.rolls == before.rolls + (due ? rolls : 0)'
            CREST = 'crest.writes == writes'
            PHANTOM = 'inside && combat.rolls == 1'
        }
    }
    $test = [Diagnostics.Process]::Start($start)
    $test.WaitForExit()
    $incomplete = $test.ExitCode -eq 2
    if ($test.ExitCode -and !$incomplete) { throw 'Gameplay checks failed' }
    if ($NegativeControls) {
        $start.RedirectStandardError = $true
        foreach ($key in $controls.Keys) {
            if ($key -like 'TACT*') {
                $start.EnvironmentVariables["WWHD_T60_${key}_NEGCTRL"] = '1'
            } else {
                $start.ArgumentList.Add('--fault')
                $start.ArgumentList.Add($key)
            }
            $test = [Diagnostics.Process]::Start($start)
            $failure = $test.StandardError.ReadToEnd().Trim()
            $test.WaitForExit()
            if ($test.ExitCode -ne 1 -or !$failure.EndsWith(": " + $controls[$key])) {
                throw "Expected the $key invariant to fail. $failure"
            }
            Write-Output "Detected $key regression as expected ($failure)"
            if ($key -like 'TACT*') {
                $start.EnvironmentVariables["WWHD_T60_${key}_NEGCTRL"] = '0'
            } else {
                $start.ArgumentList.Clear()
            }
        }
    }
    if ($incomplete) { throw 'INCOMPLETE midpoint-only gameplay opportunities' }
} finally {
    Pop-Location
}
