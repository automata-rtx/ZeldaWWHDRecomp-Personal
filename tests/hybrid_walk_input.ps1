# Real Link procedures with supplied engine services and level-ground toe samples.
param(
    [string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
    [string]$Python = 'python',
    [switch]$NegativeControls
)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-walk-input'
    New-Item -ItemType Directory -Force $out | Out-Null
    function Export-WalkCode($unit, $pattern) {
        $path = if ($unit -eq 'lib') { 'SSystem/SComponent/c_lib.cpp' } else { "d/actor/d_a_player_main_$unit.cpp" }
        $found = [regex]::Matches((Get-Content -Raw "decomp/wwhd_src/$path"), "(?ms)$pattern")
        if ($found.Count -ne 1) { throw "Cannot isolate $pattern in $unit" }
        $found[0].Value
    }
    & {
        '#ifdef WALK_DRIVER'
        Export-WalkCode lib '^static s32 divideSignedPPC\(.*?^\}'
        'static s16 nativeTurn(be<s16>* pValue,s32 target,s32 scale,s32 maxStep,s32 minStep) {'
        Export-WalkCode lib '^    s32 x = \*pValue;\s+s16 diff = .*?^    \*pValue = target;\s+return 0;\s*\}(?=\s*/\* 0200F428)'
        'f32 player04bAddCalc(be<f32>* pValue,float target,float scale,float maxStep,float minStep) {'
        Export-WalkCode lib '^    f32 x = \*pValue;\s+if \(x == target\)\s+return std::fabs.*?^\}'
        Export-WalkCode '04b' '^static inline f32 cLib_addCalc_l\(.*?^\}'
        Export-WalkCode '04b' '^struct LkT60ShapeSnap .*?^static LkT60ShapeSnap g_lkT60ShapeSnap;'
        Export-WalkCode '04b' '^static bool lk_walkStep\(.*?^\}'
        Export-WalkCode '04b' '^namespace hybridLink \{\s+extern "C" .*?wwhd_fork_walk\(\).*?^\}\s*\}(?=\s*#endif)'
        foreach ($fn in 'setNormalSpeedF','setSpeedAndAngleNormal','procMove') {
            Export-WalkCode '04b' "^(?:BOOL|void) daPy_lk_c::$fn\(.*?^\}"
        }
        'BOOL daPy_lk_c::procWait() {'
        Export-WalkCode '04b' '^    bool atnTurn = lk_checkAttentionLock.*?^    if \(checkNextMode\(0\)\) \{.*?(?=^        if \(lkT60_waitTurnStep\(\)\))'
        '    } return TRUE; }'
        '#else'
        Export-WalkCode '03' '^static inline f32 lk_fmaddsD\(.*?^\}'
        'void daPy_lk_c::posMoveFromFootPos() { const float dt = t60::dt(); double step = toe;'
        Export-WalkCode '03' '^    auto& walk = .*?;.*?^    if \(stopped\) r = 0;'
        Export-WalkCode '03' '^    const float oldForward = part.*?(?=^    /\* true60 \(d_a_player_footga)'
        Export-WalkCode '03' '^    if \(!\(std::fabs\(v\) < 0.05f\)\) \{\s+s32 proc = mCurProc;\s+speedF = v;'
        '        (void)proc; {'
        Export-WalkCode '03' '^            u16 ay = part .*?(?=^    z0 = )'
        Export-WalkCode '03' '^    const float endX = part .*?^        current.pos.z = q\[2\];'
        '    }'
        Export-WalkCode '03' '^    if \(part\) \{\s+speed.x = \(mOldSpeed.x .*?^    \}'
        '    mOldSpeed.copy(speed); }'
        '#endif'
    } | Set-Content "$out/walk.inc" -Encoding UTF8
    $llvm = (Get-ChildItem (Split-Path $Compiler) -Filter 'libLLVM-*.dll' | Select-Object -First 1).FullName
    foreach ($unit in 'driver','motion') {
        $flags = @()
        if ($unit -eq 'driver') { $flags += '-DWALK_DRIVER' }
        & $Compiler @flags -c -flto=thin -fvisibility=hidden -std=c++20 -O2 -UNDEBUG -ffp-contract=off -Wall -Wextra -Werror "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_walk_input.cpp -o "$out/$unit.bc"
        if ($LASTEXITCODE) { throw "$unit compilation failed" }
        & $Python -B tools/decomp_build/unit_ir.py "$out/$unit.o" --libllvm $llvm --cc $Compiler --native "$out/$unit.bc"
        if ($LASTEXITCODE) { throw "$unit localization failed" }
    }
    & $Compiler -static "$out/driver.o" "$out/motion.o" -o "$out/walk.exe"
    if ($LASTEXITCODE) { throw 'Walk compilation failed' }
    if ($NegativeControls) {
        foreach ($fault in 'held','whole','steer','clip') {
            & "./$out/walk.exe" $fault
            if ($LASTEXITCODE -ne 3) { throw "Missed $fault regression" }
        }
    }
    & "./$out/walk.exe"
    if ($LASTEXITCODE) { throw 'Walk checks failed' }
} finally {
    Pop-Location
}
