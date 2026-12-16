# SPDX-License-Identifier: MPL-2.0
# FORK: local checks. Never starts the game or changes an installation.
param(
    [string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
    [string]$Python = 'python',
    [string]$CTest = 'ctest'
)
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '../..')
try {
    $out = 'build/hybrid-check'
    New-Item -ItemType Directory -Force $out | Out-Null
    foreach ($test in Get-ChildItem runtime/tools/fork/*_test.cpp) {
        $extra = @()
        if ($test.BaseName -eq 'hybrid_clock_test') { $extra += @('runtime/src/t60/t60.cpp','runtime/src/t60/t60_camera_input.cpp') }
        $exe = "$out/$($test.BaseName).exe"
        & $Compiler -std=c++20 -O2 -UNDEBUG -static -Iruntime/src -Iruntime/include -Idecomp/wwhd_src/include -Idecomp/tools/verify/include $test.FullName @extra -o $exe
        if ($LASTEXITCODE) { throw "Compilation failed for $test" }
        & $exe
        if ($LASTEXITCODE) { throw "Failure in $test" }
        Write-Output "PASS $($test.Name)"
    }
    & {
        foreach ($pair in @{"d_cc_mass_s"="dCcMassS_MngNative::Set"; "d_stage_4"="dStage_roomControl_c_checkDrawArea"}.GetEnumerator()) {
            $src = Get-Content "decomp/wwhd_src/d/$($pair.Key).cpp" -Raw
            $found = [regex]::Matches($src, "(?m)^(?:static )?void $($pair.Value)\([^\r\n;]*\) \{[\s\S]*?^\}")
            if ($found.Count -ne 1) { throw "Cannot isolate $($pair.Value)" }
            $found[0].Value
        }
    } | Set-Content "$out/world.inc" -Encoding UTF8
    foreach ($name in 'hybrid_world','hybrid_link_contacts','hybrid_body_contact') {
        $extra = @()
        if ($name -eq 'hybrid_body_contact') { $extra = @('-DGABI_GAME_BUILD=1','-DGABI_T60=1') }
        & $Compiler -std=c++20 -static -O2 -UNDEBUG -ffp-contract=off "-I$out" @extra -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include "tests/$name.cpp" -o "$out/$name.exe"
        if ($LASTEXITCODE) { throw "Compilation failed for $name" }
        & "$out/$name.exe"
        if ($LASTEXITCODE) { throw "Failure in $name" }
        Write-Output "PASS $name"
    }
    foreach ($name in 'hybrid_lifts','hybrid_surfaces','hybrid_passengers','hybrid_decks','hybrid_projectile_actors','hybrid_npc_walk') {
        & "./tests/$name.ps1" -Compiler $Compiler
        if ($LASTEXITCODE) { throw "Failure in $name" }
    }
    & ./tools/fork/hybrid_gameplay.ps1 -Compiler $Compiler -NegativeControls
    & $Python -B tools/fork/test_hybrid.py
    if ($LASTEXITCODE) { throw 'Trace verifier tests failed' }
    & $Python -B tools/fork/hybrid_audit.py
    if ($LASTEXITCODE) { throw 'Timing guard audit failed' }
    $groups = @(
        'area_sample|target_size|input_mapping|motion|t60|interp_.*|sdl_deck_gyro|camera_.*|reproj_camera|vsync.*',
        'vulkan_display_pacing_policy|vulkan_smooth_defaults.*|controller_selection|controller_reapply|hid_gamepad',
        'present_observer_.*|vulkan_worker_present_policy|vulkan_display_timing_source|presentation_queue|present_worker',
        'display_fallback|display_obscured|fixed_seed|hidden_presentation|sdl_input|sdl_gamecube.*|move_button_startup',
        'fast_forward_present|overlay_focus_matrix|sdl_background_controllers|sdl_controller_focus|sdl_steam_overlay',
        'sdl_home_button|pad_delivery|context_buttons|walk_doors_hold|gamepad_touch|turbo_steps'
    )
    $filter = '^(' + ($groups -join '|') + ')$'
    & $CTest --test-dir build/rel -R $filter --no-tests=error --output-on-failure
    if ($LASTEXITCODE) { throw 'Runtime tests failed' }
} finally {
    Pop-Location
}
