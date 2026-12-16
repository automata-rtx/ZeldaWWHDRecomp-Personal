# Offline. Exercise the production movement and mesh checks without a game image.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    $out = 'build/hybrid_npc_walk'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    function Get-NpcWalkCode([string]$file, [string]$first, [string]$end) {
        $text = Get-Content -LiteralPath "decomp/wwhd_src/$file" -Raw
        $i = $text.IndexOf($first)
        $j = $text.IndexOf($end, $i)
        if ($i -lt 0 -or $j -le $i) { throw "Missing NPC test dependency in $file" }
        $text.Substring($i, $j - $i)
    }
    & {
        Get-NpcWalkCode 'SSystem/SComponent/c_bg_s.cpp' '/* 02008254 */' '/* 020082C0 */'
        Get-NpcWalkCode 'd/d_bg_s.cpp' '/* 024EEABC */' '/* 024EEB2C */'
        Get-NpcWalkCode 'f_op/f_op_actor_mng_2.cpp' 'struct T60ArcRecord' '/* 025D6894 */' |
            ForEach-Object { "namespace {`n$_" }
    } | Set-Content "$out/npc_walk.inc" -Encoding utf8
    & $Compiler -std=c++20 -static -Wall -Wextra -Werror -ffp-contract=off "-I$out" `
        -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include `
        tests/hybrid_npc_walk.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'NPC walk compilation failed' }
    & "$out/check.exe"
    if ($LASTEXITCODE) { throw 'NPC walk checks failed' }
} finally {
    Pop-Location
}
