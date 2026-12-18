# Offline SK2 actor, frame controller and deformation with a synthetic rig.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
$src = Join-Path $PSScriptRoot '../decomp/wwhd_src'
$out = Join-Path $PSScriptRoot "../build/hybrid-lilypad-$PID"
New-Item -ItemType Directory -Force $out | Out-Null
$flags = @('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-ffp-contract=off')
& $Compiler @flags -isystem "$src/include" -isystem "$src/../tools/verify/include" -isystem "$src/../../runtime/include" -fsyntax-only "$src/d/actor/d_a_sk2.cpp"
if ($LASTEXITCODE) { throw 'SK2 production syntax failed' }

function Export-LilypadPath([string]$unit, [string]$pattern) {
    $matchesFound = [regex]::Matches((Get-Content "$src/$unit.cpp" -Raw), "(?ms)^$pattern.*?^\}")
    if ($matchesFound.Count -ne 1) { throw "Cannot isolate $pattern in $unit" }
    $matchesFound[0].Value
}
# The harness supplies the guest clock and latch storage.
Set-Content "$out/true60.h" ''
Copy-Item "$src/include/j3d_animation_t60.h" $out
& {
    Export-LilypadPath J3DAnimation 's32 J3DFrameCtrl::checkPass\('
    Export-LilypadPath J3DAnimation 'namespace j3d_t60 \{.*?^\} // namespace j3d_t60.*?^void J3DFrameCtrl::update\('
    Export-LilypadPath SSystem/SComponent/c_lib 'void cLib_addCalc0\('
} | Set-Content "$out/frame.inc"
& {
    Export-LilypadPath m_Do/m_Do_ext_tail 'void HdVertexWeight::calc\('
    Export-LilypadPath d/d_bg_w_sv 'void dBgWSv::CopyBackVtx\('
    Export-LilypadPath d/d_bg_w_sv 'BOOL dBgWSv::CrrPosWork\('
    foreach ($name in 'Sk2::dBgWDeform::MoveAfterAnmCalc','nodeCallBack','sk2Command','sk2Sway','dousa_move','sk2Geometry','sk2Midpoint','daSk2_Execute','daSk2_Delete') {
        Export-LilypadPath d/actor/d_a_sk2 "(?:static )?(?:void|BOOL) $name\("
    }
} | Set-Content "$out/actor.inc"
& $Compiler @flags -static -Wall -Werror "-I$out" -isystem "$src/include" "$PSScriptRoot/hybrid_lilypad.cpp" -o "$out/check.exe"
if ($LASTEXITCODE) { throw 'SK2 fixture compilation failed' }
& "$out/check.exe"
if ($LASTEXITCODE) { throw "SK2 regression failed with exit code $LASTEXITCODE" }
