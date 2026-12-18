# Compile the production procedures, J3D clock and radius chase without game assets.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid_boss_spin-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $link = Get-Content decomp/wwhd_src/d/actor/d_a_player_main_08.cpp -Raw
    $lib = Get-Content decomp/wwhd_src/SSystem/SComponent/c_lib.cpp -Raw
    $j3d = Get-Content decomp/wwhd_src/J3DAnimation.cpp -Raw
    $geometry = Get-Content decomp/wwhd_src/SSystem/SComponent/c_m3d.cpp -Raw
    function Export-SpinPath($source, $pattern) {
        $body = [regex]::Matches($source,"(?ms)$pattern")
        if ($body.Count -ne 1) { throw "Cannot isolate $pattern" }
        $body[0].Value
    }
    & {
        (Export-SpinPath $j3d '^namespace j3d_t60 \{.*?^void J3DFrameCtrl::update\(\) \{.*?^\}') -replace 'void J3DFrameCtrl::update','void Playback::update'
        Export-SpinPath $lib '^#define T60_STEP\(step\).*?^static inline f32 t60ArriveSlack\(.*?^\}'
        Export-SpinPath $lib '^s32 cLib_chaseF\(be<f32>\*.*?^\}'
        # Keep all overlap tests. Stop before contact point construction.
        Export-SpinPath $geometry '^f32 cM3d_Len2dSq\(.*?^\}'
        Export-SpinPath $geometry '^s32 cM3d_CylinderSpherePosition\(.*?(?=^    f32 epsilon = G_CM3D_F_ABS_MIN;)'
        '    return 1; }'
        Export-SpinPath $link '^static inline bool lk08_perFrame\(.*?^static f32 s_lk08TurnFlashAge;'
        Export-SpinPath $link '^static inline void lk08_spinRadius\(.*?^\}'
        foreach ($proc in 'procCutTurn','procCutRoll','procCutExMJ','procJumpCut') {
            Export-SpinPath $link "^BOOL daPy_lk_c::$proc\(\).*?^\}"
        }
    } | Set-Content "$out/spin.inc"
    & $Compiler -std=c++20 -static -O2 -UNDEBUG -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 "-I$out" -Itests -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_boss_spin.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Spin fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Spin fixture failed' }
} finally { Pop-Location }
