# Compile isolated Keese logic and syntax check its real guest types.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-keese'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src = 'decomp/wwhd_src'
    $options = @('-std=c++20','-DGABI_GAME_BUILD=1','-ffp-contract=off','-isystem',"$src/include",'-isystem','decomp/tools/verify/include')
    & $Compiler @options -isystem runtime/include -fsyntax-only "$src/d/actor/d_a_ki_execute.cpp" "$src/d/actor/d_a_ki_exec.cpp"
    if ($LASTEXITCODE) { throw 'Keese syntax check failed' }
    function Export-KeeseFunction($file, $name) {
        $s = Get-Content "$src/d/actor/$file.cpp" -Raw
        $region = [regex]::Matches($s, "(?ms)^static (?:BOOL|bool|void) $name\([^;{]*\) \{.*?^\}")
        if ($region.Count -ne 1) { throw "Cannot isolate $name" }
        $region[0].Value
    }
    & {
        Export-KeeseFunction d_a_ki ki_pos_move
        Export-KeeseFunction d_a_ki ki_player_bg_check
        foreach ($name in 'ki_take_hit','ki_extra','ki_correct','ki_rebound','ki_begin_flight','ki_finish_flight','ki_model') {
            Export-KeeseFunction d_a_ki_execute $name
        }
        '#include "d/actor/d_a_ki_attack_end.h"'
        foreach ($name in 'kiT60_circle','ki_atack_move') {
            Export-KeeseFunction d_a_ki_exec $name
        }
        foreach ($name in 'kiT60_settle','ki_wake_motion','ki_wait_move','ki_fly_move','ki_t60_path_end','ki_path_move','kiT60_arc','ki_t60_fire_end','ki_fire_set_move','ki_t60_knock','ki_damage_move','ki_fail_move','daKi_Execute') {
            Export-KeeseFunction d_a_ki_execute $name
        }
    } | Set-Content "$out/flight.inc" -Encoding UTF8
    $anim = Get-Content "$src/J3DAnimation.cpp" -Raw
    & {
        [regex]::Match($anim,'(?ms)^namespace j3d_t60 \{.*?^\} // namespace j3d_t60').Value
        [regex]::Match($anim,'(?ms)^void J3DFrameCtrl::update\(\) \{.*?^\}').Value
    } | Set-Content "$out/frame.inc" -Encoding UTF8
    # Use the shared ice initialization and idle/activation branches. The
    # fixture supplies the cylinder, background and rendering services.
    $reaction = Get-Content "$src/c/c_damagereaction.cpp" -Raw
    $ice = $reaction.Substring($reaction.IndexOf('static u32 enemy_ice(u32 ice) {'))
    $ice = $ice.Substring($ice.IndexOf('switch (static_cast<s8>(ei->mMode))'))
    $ice.Substring(0,$ice.IndexOf('if (static_cast<s8>(ei->mFreezeType)')) | Set-Content "$out/ice.inc" -Encoding UTF8
    & $Compiler @options -static -Wall -Wextra -Werror "-I$out" tests/hybrid_keese.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Keese fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Keese tests failed' }
    $controls = @{
        'uninitialized' = '3.75f'
        'double-turn' = '3276'
        'lost-bite' = 'recoil'
        'stale-path' = '!k.mCurrKiPathIndex'
        'double-push' = 'clipped'
        'short-wake' = 'wakes'
        'lost-horizontal' = 'horizontal'
        'lost-extra' = 'paidX'
        'lost-wall' = 'reverse'
        'whole-animation' = 'morph.evaluated'
        'linear-arc' = 'arcHeight'
    }
    foreach ($control in $controls.Keys) {
        $result = & "./$out/check.exe" $control 2>&1
        if ($LASTEXITCODE -ne 1 -or !("$result".Contains($controls[$control]))) {
            throw "Keese control $control failed at an unexpected check or escaped detection. $result"
        }
        Write-Output "Rejected $control"
    }
    $global:LASTEXITCODE = 0
} finally {
    Pop-Location
}
