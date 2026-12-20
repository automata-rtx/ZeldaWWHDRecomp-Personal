# FORK: run the actor functions with instrumented engine services.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-collapsing/fixture'
    $src = 'decomp/wwhd_src'
    New-Item -ItemType Directory -Force "$out/d","$out/f_pc" | Out-Null
    & $Compiler -std=c++20 -DGABI_GAME_BUILD=1 -DGABI_T60=1 -isystem "$src/include" -isystem decomp/tools/verify/include -isystem runtime/include -fsyntax-only "$src/d/actor/d_a_lbridge.cpp" "$src/d/actor/d_a_bdkobj.cpp"
    if ($LASTEXITCODE) { throw 'Collapsing actor syntax failed' }
    Set-Content "$out/true60.h" ''
    Set-Content "$out/d/t60_py.h","$out/f_pc/f_pc_t60_picture.h","$out/f_pc/f_pc_t60_frame_start.h" ''
    function Export-CollapseFunctions([string]$unit, [string[]]$names) {
        $file = "$src/$unit.cpp"
        $text = (Get-Content -Raw $file).Replace("`r",'')
        foreach ($name in $names) {
            $start = $text.IndexOf($name)
            if ($start -lt 0) { throw "Missing $name in $file" }
            $end = $text.IndexOf("`n}",$start)
            if ($end -lt 0) { throw "Unterminated $name in $file" }
            $text.Substring($start,$end+2-$start)
        }
    }
    Export-CollapseFunctions 'SSystem/SComponent/c_bg_s' @('bool cBgS::Regist(', 'bool cBgS::Release(') |
        Set-Content "$out/world.inc"
    Export-CollapseFunctions 'd/actor/d_a_lbridge' @(
        'static inline void registerLightBridge(', 'void daLbridge_c::CreateInit(',
        'void daLbridge_c::setMoveBGMtx(', 'static inline void lightBridgeEdge(',
        'bool daLbridge_c::_execute(', 'void daLbridge_c::sw_check(', 'void daLbridge_c::demo(',
        'void daLbridge_c::appear_bridge(', 'void daLbridge_c::disappear_bridge(', 'static BOOL daLbridge_Delete('
    ) | Set-Content "$out/light.inc"
    Export-CollapseFunctions 'd/actor/d_a_bdkobj' @(
        'static void ride_call_back(', 'static inline void tower_kaidan_move(', 'static inline void set_actor_mtx(',
        'static inline void stairMatrix(', 'static BOOL daBdkobj_Execute(', 'static BOOL daBdkobj_Delete(',
        'static BOOL useHeapInit(', 'static cPhs_State daBdkobj_Create('
    ) | Set-Content "$out/stair.inc"
    Export-CollapseFunctions 'd/actor/d_a_bdk' @('static void *obj_s_sub(') | Set-Content "$out/target.inc"
    & $Compiler -static -std=c++20 -ffp-contract=off -Wall -Werror "-I$out" "-I$src/include" tests/hybrid_collapsing.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Collapsing fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Collapsing surface regression' }
} finally { Pop-Location }
