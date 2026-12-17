# Exercise Link's actual registration branch together with the server filter.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-blade'
    New-Item -ItemType Directory -Force $out | Out-Null
    $src = Get-Content decomp/wwhd_src/d/actor/d_a_player_main_04.cpp -Raw
    $block = [regex]::Matches($src, '(?ms)^        const bool blade = fork60::blade::active.*?^        \}\s*(?=^    \} else \{\s*daPy_swBlur_)')
    if ($block.Count -ne 1) { throw 'Cannot isolate blade submission' }
    Set-Content "$out/submit.inc" $block[0].Value
    $server = Get-Content decomp/wwhd_src/SSystem/SComponent/c_cc_s.cpp -Raw
    & {
        foreach ($method in 'Set','ClrAtHitInf','ClrTgHitInf','ChkNoHitAtTg','SetAtTgCommonHitInf','ChkAtTg') {
            $body = [regex]::Matches($server, "(?ms)^(?:u32|void) cCcSState::$method\([^;{]*\) \{.*?^\}")
            if ($body.Count -ne 1) { throw "Cannot isolate collision method $method" }
            $body[0].Value
        }
    } | Set-Content "$out/server.inc"
    & $Compiler -std=c++20 -static -O2 -UNDEBUG -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_blade.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Blade compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Blade checks failed' }
    Write-Output 'PASS Hybrid blade vectors, registration, collision dispatch and receiver filters'
} finally { Pop-Location }
