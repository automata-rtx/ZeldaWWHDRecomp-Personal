# Offline only. Compile the actor functions against synthetic engine services.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-puzzles'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    function Export-PuzzleFunctions([string]$actor, [string[]]$names) {
        $file = if ($actor -eq 'event') { 'decomp/wwhd_src/d/d_event.cpp' } else { "decomp/wwhd_src/d/actor/d_a_$actor.cpp" }
        if ($actor -eq 'lib') { $file = 'decomp/wwhd_src/SSystem/SComponent/c_lib.cpp' }
        if ($actor -eq 'orders') { $file = 'decomp/wwhd_src/f_op/f_op_actor_mng_2.cpp' }
        $source = Get-Content $file -Raw
        foreach ($name in $names) {
            $pattern = "(?m)^(?:static )?(?:inline )?\w+ $name\([^;{}]*?\) \{(?:[^\r\n]*\}|[\s\S]*?^\})"
            $found = [regex]::Matches($source, $pattern)
            if ($found.Count -ne 1) { throw "Cannot isolate $name in $file" }
            $found[0].Value
        }
    }
    & {
        Export-PuzzleFunctions player_main_08 'daPy_lk_c::getTactMusic'
        Export-PuzzleFunctions swtact 'daSwTact_c::getAnswer','daSwTact_c::_execute'
        Export-PuzzleFunctions swattack 'daSwAt_c::_execute'
        Export-PuzzleFunctions swhit0 'daSwhit0_c::checkHit','daSwhit0_c::actionOffWait','daSwhit0_c::actionOnWait',
            'daSwhit0_c::actionOnTimer','daSwhit0_c::actionToOnReady','daSwhit0_c::actionToOnOrder',
            'daSwhit0_c::actionToOnDemo','daSwhit0_c::DemoProc','daSwhit0_Execute'
        'namespace TagEvent {'
        Export-PuzzleFunctions tag_event 'order','selectMjEvent','huntRange'
        '}'
        Export-PuzzleFunctions tag_event 'daTag_Event_c::getSwbit','daTag_Event_c::getEventNo',
            'daTag_Event_c::huntBlocked','daTag_Event_c::actionHunt','daTag_Event_c::actionSpeReady',
            'daTag_Event_c::actionSpeHunt','daTag_Event_c::actionMjHunt','daTag_Event_c::actionReady',
            'daTag_Event_c::actionHunt2','daTag_Event_c::actionMjReady','daTag_Event_Execute'
    } | Set-Content "$out/puzzles.inc" -Encoding UTF8
    & {
        Export-PuzzleFunctions swc00 'daSwc00_Create','daSwc00_Execute'
        Export-PuzzleFunctions warphr 'daWarphr_c::get_return_count','daWarphr_c::check_warp',
            'daWarphr_c::normal_execute','daWarphr_c::checkOrder','daWarphr_c::eventOrder','daWarphr_c::_execute'
        Export-PuzzleFunctions obj_warpt 'used','ride_CB','daObj_Warpt_c::_ride','takePotRide',
            'daObj_Warpt_c::modeEventWarp','daObj_Warpt_c::modeProc','daObj_Warpt_c::_execute'
    } | Set-Content "$out/entries.inc" -Encoding UTF8
    # The guest loader supplies the big-endian member function table.
    $pot = Get-Content decomp/wwhd_src/d/actor/d_a_obj_warpt.cpp -Raw
    $pot -creplace '(?ms)^static WarptModeEntry mode_tbl\[5\] = \{.*?^\};','static WarptModeEntry mode_tbl[5];' |
        Set-Content "$out/warpt.cpp" -Encoding utf8
    & $Compiler -std=c++20 -DGABI_GAME_BUILD=1 -DGABI_T60=1 -ffp-contract=off -isystem decomp/wwhd_src/include `
        -isystem decomp/tools/verify/include -isystem runtime/include -fsyntax-only "$out/warpt.cpp" `
        decomp/wwhd_src/d/actor/d_a_swc00.cpp decomp/wwhd_src/d/actor/d_a_warphr.cpp
    if ($LASTEXITCODE) { throw 'Entry actor production syntax check failed' }
    & {
        Get-Content 'decomp/wwhd_src/include/d/d_event_order_t60.h' | Where-Object { $_ -notmatch '^#(include|pragma)' }
        Export-PuzzleFunctions event 'EventControl::order','EventControl::beforeFlagProc','EventControl::demoCheck',
            'EventControl::potentialCheck','EventControl::endProc','EventControl::checkStart','EventControl::checkChange','EventControl::check'
        'namespace shutter {'
        Export-PuzzleFunctions btd 'gohmaShutterPending'
        Export-PuzzleFunctions orders 'order','event_prio','fopAcM_orderOtherEventIdRegister','fopAcM_orderPotentialEvent'
        '}'
        Export-PuzzleFunctions obj_magmarock 'daObjMagmarock_ride_call_back','daObjMagmarock::Act_c::stay_proc_init',
            'daObjMagmarock::Act_c::stay_proc','daObjMagmarock::Act_c::quake_proc_init'
        $lib = Get-Content 'decomp/wwhd_src/SSystem/SComponent/c_lib.cpp' -Raw
        $rates = [regex]::Match($lib, '(?ms)^#define T60_SMOOTH\(.*?^static inline f32 t60ArriveSlack.*?^\}')
        if (!$rates.Success) { throw 'Missing cLib step helpers' }
        $rates.Value
        Export-PuzzleFunctions lib 'vectorLengthHD','flattenXZHD','cLib_addCalc','cLib_addCalcPosXZ','cLib_chasePosXZ'
        Export-PuzzleFunctions obj_trap 'floats','lengthXZ','daObjTrap_c::_delete','daObjTrap_c::init_mtx',
            'daObjTrap_c::set_co_pos','daObjTrap_c::circle_search','daObjTrap_c::set_move_info',
            'daObjTrap_c::check_arrival','daObjTrap_c::check_wall','daObjTrap_c::check_block_target_pos',
            'daObjTrap_c::check_block','daObjTrap_c::set_vib_mode','daObjTrap_c::vibrate','daObjTrap_c::bound',
            'daObjTrap_c::set_shine','daObjTrap_c::shine_move','impactSound','trapTravel','trapRecoil',
            'trapPhysical','trapGeometry','daObjTrap_c::_execute'
    } | Set-Content "$out/contacts.inc" -Encoding UTF8
    # The game source rewriter supplies big-endian storage for these two mapped guards.
    $trap = Get-Content decomp/wwhd_src/d/actor/d_a_obj_trap.cpp -Raw
    $trap -creplace '(?m)^static u32 (sWallGuard|sBlockGuard);','static be<u32> $1;' |
        Set-Content "$out/trap.cpp" -Encoding utf8
    & $Compiler -std=c++20 -DGABI_GAME_BUILD=1 -DGABI_T60=1 -ffp-contract=off -isystem decomp/wwhd_src/include `
        -isystem decomp/tools/verify/include -isystem runtime/include -fsyntax-only "$out/trap.cpp"
    if ($LASTEXITCODE) { throw 'Blade trap production syntax check failed' }
    & $Compiler -static -std=c++20 -ffp-contract=off -Wall -Wextra -Werror "-I$out" -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_puzzles.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Puzzle compilation failed' }
    $failed = @()
    foreach ($case in 'actors','entries','queue','slab','trap') {
        & "./$out/check.exe" $case
        if ($LASTEXITCODE) { $failed += $case }
    }
    if ($failed) { throw "Puzzle checks failed in $failed" }
} finally {
    Pop-Location
}
