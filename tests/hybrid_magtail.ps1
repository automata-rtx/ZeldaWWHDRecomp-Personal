# Offline only. Reuse the environment fixture's actor, clock and triangle doubles.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-magtail-$PID"
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    function Get-MagtailSection($source, $start, $end) {
        $i = $source.IndexOf($start)
        if ($i -lt 0) { throw "Missing $start" }
        $j = $source.IndexOf($end, $i)
        if ($j -lt 0) { throw "Missing $end" }
        $source.Substring($i, $j-$i)
    }
    $src = 'decomp/wwhd_src'
    $actors = "$src/d/actor"
    $envHost = Get-Content tests/hybrid_environment.cpp -Raw
    $modes = Get-Content tests/hybrid_environment_modes.h -Raw
    $layout = Get-Content "$src/include/d/actor/d_a_obj_swpush.h" -Raw
    $push = Get-Content "$actors/d_a_obj_swpush.cpp" -Raw
    $mt = Get-Content "$actors/d_a_mt.cpp" -Raw
    $body = Get-Content "$actors/d_a_mt_body.cpp" -Raw
    & {
        (Get-MagtailSection $envHost '#include <cmath>' 'struct SwheavyBgW').Replace('s8 roomNo=4;', 's8 roomNo=4; struct { s16 y; } angle{};')
        Get-MagtailSection $envHost 'struct J3DModel {' 'struct SwflatBrk'
        'using mDoExt_btpAnm=Animation;'
        'namespace swpushHD {'
        Get-MagtailSection $envHost 'struct BackgroundData {' '#include "layouts.inc"'
        Get-MagtailSection $layout 'namespace daObjSwpush {' 'WWHD_SIZE(Act_c,'
        '}'
        '#include "d/actor/d_a_obj_swpush_hybrid.h"'
        Get-MagtailSection $modes 'namespace daObjSwpush {' 'bool fopAcM_isSwitch'
        Get-MagtailSection $modes 'void dComIfGp_getVibration_StartShock' 'namespace daObjSwflat'
    } | Set-Content "$out/host.inc" -Encoding UTF8
    & {
        Get-MagtailSection $push 'static daObjSwpush::Attr_c swpushAttributes' 'static swpushHD::SaveBlock* swpushSave;'
        Get-MagtailSection $push 'static u32 PrmAbstract(' '/* 02396B98 */'
        Get-MagtailSection $push 'bool daObjSwpush::Act_c::is_switch2()' '/* 023973C8 */'
        Get-MagtailSection $push 'void daObjSwpush::Act_c::top_bg_aim_req(' '// HD: An additional no-op'
        Get-MagtailSection $push 'void daObjSwpush::Act_c::demo_runSw_init(' '/* 023969BC */'
        Get-MagtailSection $push 'void daObjSwpush::Act_c::demo_non()' '/* 02399088 */'
        Get-MagtailSection $push 's32 daObjSwpush::Act_c::Mthd_Execute()' '/* 02398F7C */'
        Get-MagtailSection $push 'static void rideCB(void* bg,' '/* WWHD glue'
    } | Set-Content "$out/push.inc" -Encoding UTF8
    Get-MagtailSection $mt 'void mt_bg_check(mt_class' '/* tex_anm_set tables' |
        Set-Content "$out/ground.inc" -Encoding UTF8
    Get-MagtailSection $mt 'u8 type = fopAcM_GetParam(a_this)' 'u8 sw = (u8)a_this->current.angle.z' |
        Set-Content "$out/params.inc" -Encoding UTF8
    $roll = Get-MagtailSection $body 'void mt_move_maru(' '/* thrown:'
    Get-MagtailSection $roll 'f32 vy = i_this->speed.y;' 'if ((i_this->mAcch.m_flags & dBgS_Acch::WALL_HIT)' |
        Set-Content "$out/roll.inc" -Encoding UTF8
    & $Compiler -static -std=c++20 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-parameter "-I$out" -isystem "$src/include" -isystem decomp/tools/verify/include tests/hybrid_magtail.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Magtail compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Magtail checks failed' }
} finally { Pop-Location }
