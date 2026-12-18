# SPDX-License-Identifier: MPL-2.0
# Exercise shared production clocks with synthetic actors and no game data.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
Push-Location (Join-Path $PSScriptRoot '..')
try {
    $exe = "build/hybrid-check/interruptions-$PID.exe"
    New-Item -ItemType Directory -Force 'build/hybrid-check' | Out-Null
    & $Compiler -std=c++20 -static -O2 -UNDEBUG -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 `
        -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include `
        tests/hybrid_interruptions.cpp -o $exe
    if ($LASTEXITCODE) { throw 'Interruption check failed to compile' }
    & "./$exe"
    if ($LASTEXITCODE) { throw 'Interruption check failed' }
    foreach ($case in 'age-pause','reuse') {
        $result = & "./$exe" $case 2>&1
        $group = if ($case -eq 'reuse') { 'actor-resume' } else { 'pause-clock' }
        if ($LASTEXITCODE -ne 1 -or !($result -match "^HYBRID_CHECK $group FAIL ")) {
            throw "Negative control did not produce the expected failure for $case"
        }
        Write-Output "Rejected $case"
    }
    $global:LASTEXITCODE = 0
} finally { Pop-Location }
