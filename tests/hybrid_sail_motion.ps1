# Offline sail simulation. Supply the rest mesh in the fixture, never load model data.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid_sail_motion-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src = 'decomp/wwhd_src'
    function Get-SailMotionCode($source, $first, $after = "`n}") {
        $start = $source.IndexOf($first)
        if ($start -lt 0) { throw "Missing $first" }
        $end = $source.IndexOf($after, $start)
        if ($end -le $start) { throw "Incomplete $first" }
        if ($after -eq "`n}") { $end += 2 }
        $source.Substring($start, $end - $start)
    }
    $grid = Get-Content -Raw "$src/d/actor/d_a_grid.cpp"
    @(
        Get-SailMotionCode $grid 'static f32 grid_z_rate_tbl[' 'static void copySailLighting('
        Get-SailMotionCode $grid 'static f32 sailSin(' 'static void* allocateFromHeap('
        Get-SailMotionCode $grid 'void daHo_packet_c::setBackNrm(' 'void daHo_packet_c::updateMaterial('
        Get-SailMotionCode $grid 'static void ho_move('
        Get-SailMotionCode $grid 'bool daGrid_c::_execute('
    ) | Set-Content "$out/grid_motion.inc"

    # Keep the dt-sensitive chases behind the same guest call boundaries.
    $lib = Get-Content -Raw "$src/SSystem/SComponent/c_lib.cpp"
    @(
        Get-SailMotionCode $lib '#define T60_SMOOTH2(' '#define T60_STEP('
        Get-SailMotionCode $lib 'void cLib_addCalc2('
        Get-SailMotionCode $lib 'void cLib_addCalc0('
        Get-SailMotionCode $lib 'struct T60IntEntry {' 's32 t60AngleLFull('
        Get-SailMotionCode $lib 'static s32 divideSignedPPC('
        Get-SailMotionCode $lib 'void cLib_addCalcAngleS2('
    ) | Set-Content "$out/grid_chase.inc"
    & $Compiler -x c -Iruntime/include -c runtime/src/guest_addr_identity.c -o "$out/addr.o"
    if ($LASTEXITCODE) { throw 'Address map compilation failed' }
    & $Compiler -std=c++20 -DGABI_GAME_BUILD=1 -DGABI_T60=1 -DWWHD_DECOMP=1 `
        -ffp-contract=off -Wno-invalid-offsetof -isystem "$src/include" -isystem decomp/tools/verify/include `
        -isystem runtime/include "-I$out" -O1 -static tests/hybrid_sail_motion.cpp "$out/addr.o" -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Sail motion compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw "Sail motion fixture failed ($LASTEXITCODE)" }
} finally { Pop-Location }
