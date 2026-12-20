# Offline only. Replace glue-owned guest data declarations for syntax checking.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
$src=Join-Path $PSScriptRoot '../decomp/wwhd_src'
$out=Join-Path $PSScriptRoot "../build/hybrid-rope-lifts-$PID"
New-Item -ItemType Directory -Force "$out/d" | Out-Null
Set-Content "$out/d/t60_whole.h" ''
Set-Content "$out/true60.h" ''
$units=@{}
foreach ($unit in 'mflft','klft','icelift','obj_flame','player_main_04') {
    $code=Get-Content -Raw "$src/d/actor/d_a_$unit.cpp"
    $units[$unit]=$code
    $code=$code -replace '(?m)^static (const )?cXyz (\w+) = \{[^;]*\};','static $1cXyz $2{};'
    $code=$code -replace '(?ms)^static (GXColor|KlftSphereSource|KlftCylinderSource) (\w+) = \{[^;]*\};','static $1 $2;'
    $code=$code -replace 'static u8 ((?:un)?signedCharStorage)', 'static be<u8> $1'
    $code=$code -replace 'static u8 (l_maba_timer|m_morf_frame);','static be<u8> $1;'
    Set-Content "$out/$unit.cpp" $code
    & $Compiler -std=c++20 -DGABI_GAME_BUILD=1 -DGABI_T60=1 -isystem "$src/include" -isystem "$src/../tools/verify/include" -isystem "$src/../../runtime/include" -fsyntax-only "$out/$unit.cpp"
    if ($LASTEXITCODE) { throw "$unit syntax failed" }
}
function Export-LiftFunctions([string]$unit, [string[]]$names) {
    foreach ($name in $names) {
        $found = [regex]::Matches($units[$unit],"(?ms)^(?:static )?(?:inline )?\w+ $name\([^;\r\n]*\) \{.*?^\}")
        if ($found.Count -ne 1) { throw "Cannot isolate $name" }
        $found[0].Value
    }
}
Export-LiftFunctions klft 'klftLoad','ride_call_back','klftMatrix','klftHalf','daKlft_Execute' | Set-Content "$out/wood.inc"
Export-LiftFunctions mflft 'mflftLoad','ride_call_back','mflftMatrix','mflftCuts','mflftCountCut','mflftHit','himo_move','mflftHalf','mflft_move','daMflft_Execute' | Set-Content "$out/fire.inc"
Export-LiftFunctions icelift 'iceLoad','rideCallBack','daIlift_c::CreateInit','daIlift_c::set_next_pnt','daIlift_c::lift_normal_move','daIlift_c::path_move','icePlayer','daIlift_c::lift_wave','iceAttributes','iceHalf','daIlift_c::_execute' | Set-Content "$out/ice.inc"
Export-LiftFunctions mflft 'mflft_class::setLiftUp' | Set-Content "$out/liftup.inc"
function Export-LiftRegion($unit,$start,$end) {
    $code=$units[$unit].Replace("`r","")
    $start=$start.Replace("`r","")
    $i=$code.IndexOf($start)
    if ($i -lt 0) { throw "Missing $start" }
    $j=$code.IndexOf($end,$i)
    if ($i -lt 0 -or $j -lt 0) { throw "Missing $start" }
    $code.Substring($i,$j-$i)
}
Export-LiftRegion obj_flame 'struct FlamePreview {' '#endif' | Set-Content "$out/flame.inc"
Add-Content "$out/flame.inc" '#endif'
Export-LiftFunctions obj_flame 'Flame_Method_Execute' | Add-Content "$out/flame.inc"
Export-LiftFunctions obj_flame 'daObjFlame::Act_c::mode_l_before','daObjFlame::Act_c::mode_l_u','daObjFlame::Act_c::mode_u' | Set-Content "$out/flame_modes.inc"
$units['player_main_07']=Get-Content -Raw "$src/d/actor/d_a_player_main_07.cpp"
$units['player_main_01']=Get-Content -Raw "$src/d/actor/d_a_player_main_01.cpp"
$units['hd_anm']=Get-Content -Raw "$src/m_Do/m_Do_ext_more_anm.cpp"
Export-LiftFunctions hd_anm 'HdBckAnm::entry' | Set-Content "$out/gust_bind.inc"
Export-LiftFunctions player_main_01 'daPy_lk_c::checkHDAnmNotEnd' | Set-Content "$out/gust_visible.inc"
Export-LiftRegion player_main_01 'if (checkHDAnmNotEnd()) { /* HD: fanWindEffectDraw() */' '    lk_setList(' | Set-Content "$out/gust_draw.inc"
Export-LiftRegion player_main_07 'mFanWindAngleY = shape_angle.y;' '            fopAc_ac_c* lock = mpAttnActorLockOn;' | Set-Content "$out/swing.inc"
Export-LiftRegion player_main_04 'if (mFanWindTimer != 0 && !lkT60_atStep())' ' else if (mFanWindTimer != 0)' | Set-Content "$out/gust.inc"
Get-Content "$src/include/d/actor/d_a_player_at_t60.h" | Where-Object { $_ -match '^static inline bool lkT60_atStep\(' } | Set-Content "$out/atstep.inc"
Export-LiftRegion player_main_04 'if (mFanWindSphTimer != 0) { /* mFanWindSphTimer */' '        LinkCollisionApi::ResetAtHit(&mFanWindSph);' | Set-Content "$out/sphere.inc"
Add-Content "$out/sphere.inc" '}'
$units['player_main_03']=Get-Content -Raw "$src/d/actor/d_a_player_main_03.cpp"
Export-LiftFunctions player_main_03 'daPy_lk_c::checkLavaFace' | Set-Content "$out/lava.inc"
$units['tag_hint']=Get-Content -Raw "$src/d/actor/d_a_tag_hint.cpp"
$units['conv']=Get-Content -Raw "$src/include/d/t60conv.h"
Export-LiftRegion conv 'namespace t60c {' '/* the 30 Hz frame tag' | Set-Content "$out/hint.inc"
Add-Content "$out/hint.inc" '}'
Export-LiftRegion tag_hint 'static s32 isSwitch(' 'void daTag_Hint_c::makeEventId()' | Add-Content "$out/hint.inc"
Export-LiftFunctions tag_hint 'daTag_Hint_c::actionHunt','daTag_Hint_c::actionArrival','daTag_Hint_Execute','daTag_Hint_Create' | Add-Content "$out/hint.inc"
& $Compiler -std=c++20 -static -Wall -Werror -ffp-contract=off "-I$out" -isystem "$src/include" "$PSScriptRoot/hybrid_rope_lifts.cpp" -o "$out/verify.exe"
if ($LASTEXITCODE) { throw 'Lift fixture compilation failed' }
& "$out/verify.exe"
if ($LASTEXITCODE) { exit $LASTEXITCODE }
