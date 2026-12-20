# SPDX-License-Identifier: MPL-2.0
# Focused offline checks. Each fixture compiles its own production excerpts.
param(
    [string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
    [string]$Python = 'python'
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$fixtures = [ordered]@{
    walk_input = 'hop-launch','dodge-input','swim-thaw','swim-reverse','swim-board'
    cut_input = 'thrust-thaw','scene-clock'
    interruptions = 'pause-clock','actor-resume','pause-duration'
    blade = 'sword-handoff'
    projectile_flight = 'arrow-water','arrow-rebound'
    st_parts = 'head-damage','upper-landing','paused-flight'
    rope_lifts = 'rope-hint','rope-support','rope-release','rope-lava','rope-damage'
    sailing = 'swift-wind','cannon-fire','cannon-gate','cannon-aim'
    water = 'landing-turn','boss-warp'
    vegetation = 'grass-draw'
    plants = 'flower-draw'
}

# Missing output (including an early assertion or extraction failure)
# is different from measuring incorrect gameplay. Both block acceptance.
$failed = @()
$missing = @()
$errors = @()
foreach ($name in $fixtures.Keys) {
    $options = @{ Compiler = $Compiler }
    if ($name -in 'walk_input','water') { $options.Python = $Python }
    if ($name -in 'walk_input','cut_input') { $options.NegativeControls = $true }
    $seen = @{}
    $errorText = ''
    try {
        & "$PSScriptRoot/../../tests/hybrid_$name.ps1" @options | ForEach-Object {
            Write-Output $_
            if ($_ -match '^HYBRID_CHECK ') {
                if ($_ -cnotmatch '^HYBRID_CHECK ([a-z-]+) (PASS|FAIL) checks=([1-9][0-9]*) failures=([0-9]+)$') {
                    throw "Malformed result $_"
                }
                $id = $Matches[1]
                $bad = $Matches[2] -eq 'FAIL'
                if ($id -cnotin $fixtures[$name] -or $seen.ContainsKey($id) -or
                    $bad -ne ([long]$Matches[4] -gt 0) -or [long]$Matches[4] -gt [long]$Matches[3]) {
                    throw "Unexpected, duplicate or inconsistent result $_"
                }
                $seen[$id] = $true
                if ($bad) { $failed += $id }
            }
        }
        if ($LASTEXITCODE) { throw "Exit $LASTEXITCODE" }
    } catch {
        $errorText = $_.Exception.Message
    }
    foreach ($id in $fixtures[$name]) {
        if (!$seen.ContainsKey($id)) { $missing += $id }
    }
    if ($errorText) {
        $errors += $name
        Write-Warning "hybrid_$name - $errorText"
    }
}
if ($failed.Count) { Write-Warning "Measured failures - $($failed -join ', ')" }
if ($missing.Count) { Write-Warning "Missing evidence - $($missing -join ', ')" }
if ($errors.Count -or $failed.Count -or $missing.Count) {
    throw "Hybrid regression checks failed ($($failed.Count) groups failed, $($missing.Count) missing, $($errors.Count) unsuccessful fixture scripts)"
}
