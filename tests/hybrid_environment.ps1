# Offline only. Isolate the actual switch modes, callback and save accessors.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-environment'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    function Export-EnvironmentFunctions([string]$file, [string[]]$names) {
        $source = Get-Content "decomp/wwhd_src/$file.cpp" -Raw
        foreach ($name in $names) {
            $pattern = "(?m)^(?:static )?(?:inline )?[\w:*]+ [*]?$name\([^\r\n;]*\) \{(?:[^\r\n]*\}|[\s\S]*?^\})"
            $found = [regex]::Matches($source, $pattern)
            if ($found.Count -ne 1) { throw "Cannot isolate $name in $file" }
            $found[0].Value
        }
    }
    $heavy = 'd/actor/d_a_obj_swheavy'
    $light = 'd/actor/d_a_obj_swlight'
    $push = 'd/actor/d_a_obj_swpush'
    $flat = 'd/actor/d_a_obj_swflat'
    # Static registration data normally receives be<> storage from the source rewriter.
    @'
void swlightRegister(unsigned int*);
void swlightInitChar(unsigned char*);
void swlightInitByte(unsigned char*);
#include "d/actor/d_a_obj_swlight.cpp"
'@ | Set-Content "$out/light-syntax.cpp" -Encoding UTF8
    $syntax = @("$out/light-syntax.cpp",'decomp/wwhd_src/SSystem/SComponent/c_cc_s.cpp',
        'decomp/wwhd_src/d/d_s_play_8.cpp','decomp/wwhd_src/d/d_kankyo_rain_poison_move.cpp')
    foreach ($name in 'obj_swheavy','obj_swflat','tag_light','npc_md_exec','obj_mmrr','obj_swpush','player_main_04') {
        $src = Get-Content "decomp/wwhd_src/d/actor/d_a_$name.cpp" -Raw
        # Guest globals are initialized by the game data image.
        $src = $src -replace '(?ms)^(static (?:const )?(?:Mmrr\w+|daObjSwpush::Attr_c|cXyz|GXColor) \w+(?:\[4\])?) = \{.*?;', '$1;'
        $src = $src -replace 'static const ((?:Mmrr\w+|cXyz|GXColor) \w+);','static $1;'
        $src = $src -replace '(?ms)^(static SwpushProcEntry \w+\[\d\]) = \{.*?;', '$1;'
        $src = $src -replace 'static u8 (m_morf_frame|l_maba_timer);', 'static be<u8> $1;'
        $src | Set-Content "$out/$name.cpp" -Encoding UTF8
        $syntax += "$out/$name.cpp"
    }
    & $Compiler -std=c++20 -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 -Idecomp/wwhd_src -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include -isystem runtime/include -fsyntax-only @syntax
    if ($LASTEXITCODE) { throw 'Environment actor syntax failed' }
    & {
        foreach ($file in $heavy,$light,$push,$flat) {
            $header = Get-Content "decomp/wwhd_src/include/$file.h" -Raw
            $header.Substring($header.IndexOf('namespace daObj'), $header.IndexOf('struct Act_c') - $header.IndexOf('namespace daObj'))
            [regex]::Match($header,'(?ms)^struct Act_c .*?^};').Value
            '}'
        }
    } | Set-Content "$out/layouts.inc" -Encoding UTF8
    & {
        Export-EnvironmentFunctions $heavy 'PrmAbstract','isSwitch','plateClock','rideCB'
        $modes = 'calc_top_pos','top_bg_aim_req','set_push_flag','mode_upper_init','mode_upper','mode_lower_init','mode_lower',
            'mode_u_l_init','mode_u_l','mode_l_u_init','mode_l_u','_execute'
        Export-EnvironmentFunctions $heavy ($modes | ForEach-Object { "daObjSwheavy::Act_c::$_" })
    } | Set-Content "$out/heavy.inc" -Encoding UTF8
    & {
        $lib = Get-Content 'decomp/wwhd_src/SSystem/SComponent/c_lib.cpp' -Raw
        [regex]::Match($lib,'(?ms)^#define T60_STEP\(step\).*?^\s*step = fmuls_ppc\(step, t60::dt\(\)\);').Value
        Export-EnvironmentFunctions 'SSystem/SComponent/c_lib' 't60ArriveSlack','cLib_chaseF'
        '#undef T60_STEP'
        $anm = Get-Content 'decomp/wwhd_src/J3DAnimation.cpp' -Raw
        [regex]::Match($anm,'(?ms)^namespace j3d_t60 \{.*?^\} // namespace j3d_t60').Value
        Export-EnvironmentFunctions 'J3DAnimation' 'J3DFrameCtrl::update'
    } | Set-Content "$out/lamp.inc" -Encoding UTF8
    & {
        Export-EnvironmentFunctions 'm_Do/m_Do_ext_material_anm' 'material_layout::mDoExt_baseAnm::play'
        Export-EnvironmentFunctions 'd/d_wind_arrow' 'dWindArrow_c::execute'
    } | Set-Content "$out/arrow.inc" -Encoding UTF8
    & {
        Export-EnvironmentFunctions 'd/d_detect' 'search_tag_light','dDetectState_c::chk_light'
        'namespace daTagLight {'
        Export-EnvironmentFunctions 'd/actor/d_a_tag_light' 'PrmAbstract','Act_c::chk_sw','Act_c::chk_light','Act_c::_execute'
        '}'
        'namespace daObjSwlight {'
        Export-EnvironmentFunctions $light 'PrmAbstract','prm','sw','switch_write','sound'
        $modes = 'set_cc','chk_light','power_up','power_down','is_switch2','mode_norm_moon_init','mode_norm_sun_init',
            'mode_active_moon_init','mode_active_sun_init','mode_norm_moon','mode_norm_sun','mode_active_moon','mode_active_sun','_execute'
        Export-EnvironmentFunctions $light ($modes | ForEach-Object { "Act_c::$_" })
        '}'
    } | Set-Content "$out/light.inc" -Encoding UTF8
    & {
        'namespace daObjSwpush {'
        $yellow = Get-Content "decomp/wwhd_src/$push.cpp" -Raw
        [regex]::Match($yellow,'(?ms)^static daObjSwpush::Attr_c swpushAttributes.*?^static s8 swpushTriangleIds[^;]+;').Value
        Export-EnvironmentFunctions $push 'PrmAbstract','is_switch','daObjSwpush::Act_c::is_switch2','rideCB'
        Export-EnvironmentFunctions $push (@('demo_non','demo_non_init','demo_reqPause_init','demo_reqPause','demo_runPause_init','demo_runPause','demo_stop_puase','demo_reqSw_init','demo_reqSw','demo_runSw_init','demo_runSw','calc_top_pos','top_bg_aim_req','mode_upper_init','mode_upper','mode_lower_init','mode_lower','mode_u_l_init','mode_u_l','mode_l_u_init','mode_l_u','set_push_flag','Mthd_Execute') | ForEach-Object { "daObjSwpush::Act_c::$_" })
        '}'
        'namespace daObjSwflat {'
        Export-EnvironmentFunctions $flat 'PrmAbstract','daObjSwflat::Act_c::Execute'
        '}'
        'namespace daObjMmrr {'
        Export-EnvironmentFunctions 'd/actor/d_a_obj_mmrr' 'Act_c::chk_light','Act_c::_execute'
        '}'
    } | Set-Content "$out/more.inc" -Encoding UTF8
    $player = Get-Content 'decomp/wwhd_src/d/actor/d_a_player_main_04.cpp' -Raw
    [regex]::Matches($player,'(?ms)^extern "C" [^\r\n]*void wwhd_fork_(?:held|link)_light\([^\r\n]*\) \{.*?^\}').Value |
        Set-Content "$out/held.inc" -Encoding UTF8
    $executor = Get-Content 'decomp/wwhd_src/f_pc/f_pc_executor.cpp' -Raw
    & {
        foreach ($name in 'forkHybridProfile','fpcEx_Execute','wwhd_t60_proc_converted') {
            $body = [regex]::Matches($executor,"(?ms)^[^\r\n{};]*\b$name\([^;{}\r\n]*\) \{.*?^\}")
            if ($body.Count -ne 1) { throw "Cannot isolate $name" }
            $body[0].Value
        }
    } | Set-Content "$out/executor.inc" -Encoding UTF8
    & $Compiler -static -std=c++20 -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-parameter "-I$out" -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_environment.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Environment compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Environment checks failed' }
    foreach ($fault in 'half-lamp','lost-reentry','stale-boots') {
        $failure = & "./$out/check.exe" $fault 2>&1
        if ($LASTEXITCODE -ne 1 -or "$failure" -notmatch 'line \d+ frame') {
            throw "Environment fault $fault was not detected"
        }
        Write-Output "Rejected $fault"
    }
    $server='SSystem/SComponent/c_cc_s'
    $weather = Get-Content decomp/wwhd_src/d/d_kankyo_rain_poison_move.cpp -Raw
    foreach ($sample in @(
        @('poison-half','if (light && state == ParticleMoving)', '#endif'),
        @('poison-curse','if (current == hero &&','count = (u32)at<Environment>'))) {
        $lo = $weather.IndexOf($sample[1])
        $hi = $weather.IndexOf($sample[2],$lo)
        if ($lo -lt 0 -or $hi -le $lo) { throw "Cannot isolate $($sample[0])" }
        $weather.Substring($lo,$hi-$lo) | Set-Content "$out/$($sample[0]).inc" -Encoding UTF8
    }
    $start = $weather.IndexOf('s32 timer = (s16)at<POISON_EFF>')
    $end = $weather.IndexOf('} else if ((u8)at<POISON_EFF>', $start)
    if ($start -lt 0 -or $end -le $start) { throw 'Cannot isolate poison timer' }
    ($weather.Substring($start,$end-$start) + '}') | Set-Content "$out/poison-timer.inc" -Encoding UTF8
    $play = Get-Content decomp/wwhd_src/d/d_s_play_8.cpp -Raw
    $early = [regex]::Match($play, '(?m)^ +if \(audio\.midpoint .*\r?\n +fork60::beam::receiver\(\);')
    if (!$early.Success) { throw 'Cannot isolate held shield registration' }
    $early.Value | Set-Content "$out/poison-receiver.inc" -Encoding UTF8
    $start = $play.IndexOf('if (t60_world_runs(kT60W_Poison))')
    $end = $play.IndexOf('if (t60_world_runs(kT60W_BgMove))')
    if ($start -lt 0 -or $start -ge $end) { throw 'Cannot isolate scene poison dispatch' }
    $play.Substring($start,$end-$start) | Set-Content "$out/poison-dispatch.inc" -Encoding UTF8
    Export-EnvironmentFunctions $server 'cCcSState::Set','cCcSState::ClrAtHitInf','cCcSState::ClrTgHitInf','cCcSState::ChkNoHitAtTg','cCcSState::SetAtTgCommonHitInf','cCcSState::ChkAtTg' |
        Set-Content "$out/server.inc" -Encoding UTF8
    Export-EnvironmentFunctions $server 'cCcSState::Move' | Set-Content "$out/beam-move.inc" -Encoding UTF8
    & $Compiler -static -std=c++20 -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_environment_beams.cpp -o "$out/beams.exe"
    if ($LASTEXITCODE) { throw 'Beam compilation failed' }
    & "./$out/beams.exe"
    if ($LASTEXITCODE) { throw 'Beam checks failed' }
    foreach ($fault in 'stale-held','wall-leak','early-clip','last-face','poison-stale','poison-disabled','poison-early') {
        $failure = & "./$out/beams.exe" $fault 2>&1
        if ($LASTEXITCODE -ne 1 -or "$failure" -notmatch 'beam line \d+') {
            throw "Beam fault $fault was not detected"
        }
        Write-Output "Rejected $fault"
    }
    $global:LASTEXITCODE=0
} finally {
    Pop-Location
}
