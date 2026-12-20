# Offline actor steering. Reuse the walking fixture's synthetic room, terrain and yaw table.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    $out = "build/hybrid_npc_steering-$PID"
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src = 'decomp/wwhd_src'
    $flags = @('-std=c++20','-ffp-contract=off','-isystem',"$src/include",
               '-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    # UK's guest particleScale initializer normally goes through autoglue.
    (Get-Content "$src/d/actor/d_a_npc_uk.cpp" -Raw).Replace('static cXyz particleScale = {0.0f, 0.0f, 0.0f};',
        'extern cXyz particleScale;') | Set-Content "$out/uk.cpp"
    & $Compiler @flags -DGABI_GAME_BUILD=1 -DGABI_T60=1 -Wno-tautological-undefined-compare -fsyntax-only `
        "$src/d/actor/d_a_npc_mk.cpp" "$src/d/actor/d_a_npc_roten_exec.cpp" "$out/uk.cpp"
    if ($LASTEXITCODE) { throw 'NPC steering syntax check failed' }

    function Get-SteeringRegion($file, $pattern) {
        $matchesFound = [regex]::Matches((Get-Content $file -Raw), "(?ms)$pattern")
        if ($matchesFound.Count -ne 1) { throw "Cannot isolate $pattern in $file" }
        $matchesFound[0].Value
    }
    & {
        Get-SteeringRegion tests/hybrid_npc_walk.cpp '^#include <cassert>.*?(?=^struct Kf1Path)'
        Get-SteeringRegion tests/hybrid_npc_walk.cpp '^static void step\(bool first\).*?^\}'
    } | Set-Content "$out/fixture.inc"
    & {
        Get-SteeringRegion "$src/SSystem/SComponent/c_bg_s.cpp" '/\* 02008254 \*/.*?(?=/\* 020082C0)'
        Get-SteeringRegion "$src/d/d_bg_s.cpp" '/\* 024EEABC \*/.*?(?=/\* 024EEB2C)'
        Get-SteeringRegion "$src/f_op/f_op_actor_mng_2.cpp" 'namespace \{\s*struct T60ArcRecord.*?(?=/\* 025D6894)'
        Get-SteeringRegion "$src/SSystem/SComponent/c_lib.cpp" '^#define T60_SMOOTH2\(.*?(?=using Float =)'
        Get-SteeringRegion "$src/SSystem/SComponent/c_lib.cpp" '/\* 0200ED84 \*/.*?(?=/\* 0200EDC8)'
        Get-SteeringRegion "$src/SSystem/SComponent/c_lib.cpp" '/\* 0200F5C8 \*/.*?(?=/\* 0200F62C)'
    } | Set-Content "$out/npc_walk.inc"
    foreach ($name in 'mk','uk','roten_exec') {
        $file = "$src/d/actor/d_a_npc_$name.cpp"
        & {
            'void mid() {'
            Get-SteeringRegion $file '^        if \(hybridNpc::midpoint\(\).*?(?=^        return )'
            '}'
            if ($name -eq 'roten_exec') {
                Get-SteeringRegion $file '^void daNpcRoten_c::executeWalk\(\).*?^\}' |
                    ForEach-Object { $_.Replace('daNpcRoten_c::','') }
            } else {
                foreach ($method in 'nextVisitMode','visitProc') {
                    Get-SteeringRegion $file "^(u8|void) daNpc_\w+_c::$method\(\).*?^\}" |
                        ForEach-Object { $_ -replace 'daNpc_\w+_c::','' }
                }
                'void visit() { assert(nextVisitMode() == mVisitMode);'
                if ($name -eq 'mk') {
                    'f32 temp = 0;'
                    Get-SteeringRegion $file '^        visitProc\(\);.*?cLib_chaseF\(.*?;'
                } else {
                    Get-SteeringRegion $file '^    visitProc\(\);.*?cLib_chaseF\(.*?;'
                }
                '}'
            }
        } | Set-Content "$out/$name.inc"
    }
    Get-SteeringRegion "$src/d/actor/d_a_npc_mk_static.cpp" '^f32 daNpc_Mk_Static_c::getSpeedF.*?^\}' |
        ForEach-Object { $_.Replace('daNpc_Mk_Static_c::','') } | Set-Content "$out/speed.inc"
    & $Compiler @flags -static -Wall -Wextra -Werror -Wno-unneeded-internal-declaration -UNDEBUG "-I$out" -Itests tests/hybrid_npc_steering.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'NPC steering compilation failed' }
    & "$out/check.exe"
    if ($LASTEXITCODE) { throw 'NPC steering checks failed' }
} finally { Pop-Location }
