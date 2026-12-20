# FORK: compile selected actor functions verbatim against small engine doubles.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-surfaces'
    New-Item -ItemType Directory -Force "$out/d" | Out-Null
    Set-Content "$out/true60.h" ''
    Set-Content "$out/d/t60_whole.h" ''
    function Export-ActorFunction([string]$unit,[string]$name,[string]$output) {
        $src = (Get-Content -Raw "decomp/wwhd_src/$unit.cpp").Replace("`r",'')
        $start = $src.IndexOf($name)
        if ($start -lt 0) { throw "Missing $name" }
        $end = $src.IndexOf("`n}",$start)
        if ($end -lt 0) { throw "Unterminated $name" }
        Set-Content "$out/$output.inc" $src.Substring($start,$end+2-$start)
    }
    Export-ActorFunction d/actor/d_a_obj_ferris 'BOOL Act_c::_execute()' wheel
    Export-ActorFunction d/actor/d_a_obj_ferris 'void Act_c::set_mtx(' matrices
    Export-ActorFunction d/actor/d_a_obj_ferris 'void Act_c::set_collision()' shapes
    Export-ActorFunction d/actor/d_a_obj_ferris 'void ride_call_back(dBgW *bg,' ride
    Export-ActorFunction d/actor/d_a_obj_ferris 'void Act_c::angle_mng()' wave
    Export-ActorFunction d/actor/d_a_obj_ferris 'void Act_c::rot_mng()' rotation
    Export-ActorFunction d/actor/d_a_leaflift 's32 daLlift_c::_execute()' leaf
    Export-ActorFunction d/actor/d_a_leaflift 's32 daLlift_c::MoveDownLift()' descent
    Export-ActorFunction d/actor/d_a_leaflift 'static void rideCallBack(dBgW* bg,' leafRide
    Export-ActorFunction SSystem/SComponent/c_lib 'f32 cLib_addCalc(' chase
    Export-ActorFunction SSystem/SComponent/c_lib 'void cLib_addCalc2(' ease
    Export-ActorFunction d/actor/d_a_obj_balancelift 'void daBalancelift_c::calc_weight()' weight
    $lift = Get-Content -Raw decomp/wwhd_src/d/actor/d_a_obj_balancelift.cpp
    $start = $lift.IndexOf('s32 daObjBlift_ride_actor_check(')
    $end = $lift.IndexOf('void daBalancelift_c::calc_quat()')
    Set-Content "$out/feedback.inc" $lift.Substring($start,$end-$start)
    # Supply the resource handle normally emitted by the guest-data glue.
    Set-Content "$out/balance.cpp" ($lift.Replace('static void* sResourceManager;', 'static gptr<void> sResourceManager;'))
    & $Compiler -std=c++20 -DGABI_GAME_BUILD=1 -DGABI_T60=1 -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include -isystem runtime/include -fsyntax-only "$out/balance.cpp"
    if ($LASTEXITCODE) { throw 'Balance unit syntax failed' }
    Export-ActorFunction d/actor/d_a_bridge_exec 'static inline void control1(' bridge
    Export-ActorFunction d/actor/d_a_bwdg 'static void wave_cont(' sand
    & $Compiler -static -std=c++17 -ffp-contract=off -Wall -Werror "-I$out" -Idecomp/wwhd_src/include tests/hybrid_surfaces.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Surface compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Surface regression' }
} finally { Pop-Location }
