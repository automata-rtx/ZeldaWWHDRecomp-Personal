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
        # Test registration against the consumer that actually runs. A new
        # midpoint Prepare can then use its own list without a parity failure.
        $scene = Get-Content decomp/wwhd_src/d/d_s_play_8.cpp -Raw
        $prepare = [regex]::Matches($scene, '(?m)^\s*if\s*\((?<predicate>[^;{}]+?)\)\s*dScnPlyAPI_prepareMassCollision\(')
        if ($prepare.Count -ne 1) { throw 'Cannot isolate mass collision consumer' }
        "bool preparesMass() { return $($prepare[0].Groups['predicate'].Value); }"
    } | Set-Content "$out/world.inc" -Encoding UTF8
    & $Compiler -std=c++20 -static -O2 -UNDEBUG -ffp-contract=off "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_world.cpp -o "$out/hybrid_world.exe"
    if ($LASTEXITCODE) { throw 'Compilation failed for hybrid_world' }
    & "$out/hybrid_world.exe"
    if ($LASTEXITCODE) { throw 'Failure in hybrid_world' }
    Write-Output 'PASS hybrid_world'
    $failed = @()
    foreach ($name in 'hero_mode','fork_shader_merge','fork_jump_merge','hybrid_arrival','hybrid_enemy_flash','hybrid_valoo','hybrid_orbit','hybrid_pickup_audio','hybrid_link_contacts','hybrid_climb','hybrid_body_contact',
            'hybrid_lifts','hybrid_surfaces','hybrid_passengers','hybrid_decks',
    'hybrid_deform','hybrid_bridge','hybrid_lilypad','hybrid_collapsing','hybrid_trap_damage',
            'hybrid_projectile_actors','hybrid_puzzles','hybrid_environment','hybrid_sail_motion','hybrid_sail_cloth',
            'hybrid_magtail','hybrid_fairy','hybrid_gohma_intro',
            'hybrid_enemies','hybrid_knockback','hybrid_combat','hybrid_capture','hybrid_boko_drops',
            'hybrid_keese','hybrid_stalfos','hybrid_battle',
            'hybrid_boss_sand','hybrid_boss_rock','hybrid_boss_king',
            'hybrid_boss_flower','hybrid_boss_light','hybrid_boss_spin',
            'hybrid_forest_motion','hybrid_tower_actors','hybrid_sand_physics',
            'hybrid_king_motion','hybrid_mini_combat','hybrid_phantom_physics',
            'hybrid_wizard','hybrid_darknut','hybrid_skull',
            'hybrid_npc_walk','hybrid_npc_steering','hybrid_companions',
            'hybrid_world_input','hybrid_follow') {
        try {
            $options = @{}
            if ($name -in 'hybrid_valoo','hybrid_pickup_audio','hybrid_tower_actors','hybrid_mini_combat') {
                $options.Python = $Python
            }
            if ($name -in 'hybrid_battle','hybrid_follow','fork_jump_merge') { $options.NegativeControls = $true }
            & "./tests/$name.ps1" -Compiler $Compiler @options
            if ($LASTEXITCODE) { throw "Exit $LASTEXITCODE" }
        } catch {
            $failed += $name
            Write-Warning "FAIL $name - $_"
        }
    }
    $incomplete = @()
    try {
        & ./tools/fork/hybrid_gameplay.ps1 -Compiler $Compiler -NegativeControls
    } catch {
        if ($_.Exception.Message -like 'INCOMPLETE *') {
            $incomplete += $_.Exception.Message
        } else {
            $failed += 'hybrid_gameplay'
            Write-Warning "FAIL hybrid_gameplay - $_"
        }
    }
    & $Python -B tools/fork/test_hybrid.py
    if ($LASTEXITCODE) { throw 'Trace verifier tests failed' }
    & $Python -B decomp/tools/true60/hybrid_pair_test.py
    if ($LASTEXITCODE) { throw 'Hybrid comparator tests failed' }
    & $Python -B -m unittest discover -s tools/gametest -p 'test_*.py'
    if ($LASTEXITCODE) { throw 'Legacy capture routing tests failed' }
    & $Python -B -m unittest discover -s tools/bench -p 'test_check_move_speed.py'
    if ($LASTEXITCODE) { throw 'Movement trace routing tests failed' }
    & $Python -B tools/fork/hybrid_audit.py
    if ($LASTEXITCODE) { throw 'Scheduler or source inventory check failed' }
    $groups = @(
        'area_sample|target_size|input_mapping|motion|cannon_mouse|t60|interp_.*|sdl_deck_gyro|camera_.*|reproj_camera|vsync.*',
        'vulkan_display_pacing_policy|vulkan_smooth_defaults.*|controller_selection|controller_reapply|hid_gamepad',
        'present_observer_.*|vulkan_worker_present_policy|vulkan_display_timing_source|presentation_queue|present_worker',
        'display_fallback|display_obscured|fixed_seed|hidden_presentation|sdl_input|sdl_gamecube.*|move_button_startup',
        'fast_forward_present|overlay_focus_matrix|sdl_background_controllers|sdl_controller_focus|sdl_steam_overlay',
        'sdl_home_button|pad_delivery|context_buttons|walk_doors_hold|gamepad_touch|turbo_steps'
    )
    $filter = '^(' + ($groups -join '|') + ')$'
    & $CTest --test-dir build/rel -R $filter --no-tests=error --output-on-failure
    if ($LASTEXITCODE) { $failed += 'runtime' }
    try {
        & ./tools/fork/hybrid-regressions.ps1 -Compiler $Compiler -Python $Python
    } catch {
        $failed += 'hybrid-regressions'
        Write-Warning $_.Exception.Message
    }
    if ($failed.Count) { Write-Warning "Hybrid fixture failures - $($failed -join ', ')" }
    if ($incomplete.Count) { Write-Warning ($incomplete -join ', ') }
    if ($failed.Count -or $incomplete.Count) { throw 'Hybrid checks did not establish acceptance' }
} finally {
    Pop-Location
}
