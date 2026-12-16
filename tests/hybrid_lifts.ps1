# FORK: isolated host checks. No game, runtime, generated glue or assets.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    New-Item -ItemType Directory -Path build/lifts/d -Force | Out-Null
    foreach ($file in 'build/lifts/true60.h','build/lifts/d/t60_whole.h') {
        if (!(Test-Path -LiteralPath $file)) { New-Item -ItemType File -Path $file | Out-Null }
    }
    & $Compiler -static -std=c++17 -Wall -Wextra -Werror -ffp-contract=off -Ibuild/lifts -Idecomp/wwhd_src/include tests/hybrid_lifts.cpp -o build/lifts/check-static.exe
    if ($LASTEXITCODE) { throw 'Lift test compilation failed' }
    & ./build/lifts/check-static.exe
    if ($LASTEXITCODE) { throw 'Lift checks failed' }
} finally {
    Pop-Location
}
