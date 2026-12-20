# FORK: isolated host checks with the Hlift actor's movement functions.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    New-Item -ItemType Directory -Path build/lifts/d -Force | Out-Null
    foreach ($file in 'build/lifts/true60.h','build/lifts/d/t60_whole.h') {
        if (!(Test-Path -LiteralPath $file)) { New-Item -ItemType File -Path $file | Out-Null }
    }
    $actor = Get-Content -Raw decomp/wwhd_src/d/actor/d_a_obj_hlift.cpp
    $lib = Get-Content -Raw decomp/wwhd_src/SSystem/SComponent/c_lib.cpp
    @(
        foreach ($name in 'cLib_chaseF','Act_c::mode_l_u','Act_c::mode_u_l','Act_c::rot_set','Act_c::Execute') {
            $code = if ($name -eq 'cLib_chaseF') { $lib } else { $actor }
            $found = [regex]::Matches($code, "(?m)^(?:s32|void) $name\([^;\r\n]*\) \{[\s\S]*?^\}")
            if ($found.Count -ne 1) { throw "Cannot isolate $name" }
            $found[0].Value
        }
    ) | Set-Content build/lifts/hlift.inc -Encoding utf8
    & $Compiler -static -std=c++17 -Wall -Wextra -Werror -ffp-contract=off -Ibuild/lifts -Idecomp/wwhd_src/include tests/hybrid_lifts.cpp -o build/lifts/check-static.exe
    if ($LASTEXITCODE) { throw 'Lift test compilation failed' }
    & ./build/lifts/check-static.exe
    if ($LASTEXITCODE) { throw 'Lift checks failed' }
} finally {
    Pop-Location
}
