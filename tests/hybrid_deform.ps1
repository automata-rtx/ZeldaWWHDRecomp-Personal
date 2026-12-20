# Offline saved-vertex movement through the production BG server.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out='build/hybrid-deform'
    New-Item -ItemType Directory -Force $out | Out-Null
    function Get-DeformSource([string]$source,[string]$start,[string]$stop) {
        $a=$source.IndexOf($start)
        if ($a -lt 0) { throw "Missing $start" }
        $b=$source.IndexOf($stop,$a)
        if ($b -le $a) { throw "Missing end for $start" }
        return $source.Substring($a,$b-$a)
    }
    $bg=Get-Content -Raw decomp/wwhd_src/d/d_bg_s.cpp
    $world=Get-Content -Raw decomp/wwhd_src/d/d_bg_w.cpp
    $sv=Get-Content -Raw decomp/wwhd_src/d/d_bg_w_sv.cpp
    $svh=Get-Content -Raw decomp/wwhd_src/include/d/d_bg_w_sv.h
    $runtime=Get-Content -Raw runtime/src/t60/t60.cpp
    @(
        Get-DeformSource $runtime 'static std::unordered_map<uint32_t, uint32_t> g_latch;' '// Per-frame holds'
        Get-DeformSource $bg '#include "d/actor/fork_surface_rate.h"' '#endif'
        Get-DeformSource $svh 'struct BgSvTri {' 'void *operator_new('
        Get-DeformSource $sv 'static const f32 normalEpsilon' 'static const u32 headerPiMinBits'
        Get-DeformSource $sv 'void dBgWSv::CopyBackVtx()' '// HD: compiler-generated initialization'
        'namespace BgSystemHD {'
        Get-DeformSource $bg 'struct cBgS_PolyInfo {' 'struct Triangle {'
        Get-DeformSource $bg 'struct ActorView {' 'struct Check {'
        Get-DeformSource $bg 'struct BgVtable {' 'struct dBgS {'
        '}'
    ) | Set-Content "$out/views.inc"
    @(
        Get-DeformSource $bg 'void dBgS_MoveBGProc_Typical(' '/* 024EE6D8 */'
        Get-DeformSource $world 'void background_world::dBgW::CrrPos(' '/* cBgW::GetPolyInfId'
    ) | Set-Content "$out/rigid.inc"
    @(
        Get-DeformSource $bg 'void BgSystemHD::dBgS::ClrMoveFlag()' '/* 024EEA00 */'
        Get-DeformSource $bg 'u32 BgSystemHD::dBgS::Regist(' '// HD: uses the global'
        '#if GABI_T60'
        Get-DeformSource $bg 'extern "C" __attribute__((visibility("default"))) void wwhd_fork_attach' '/* 024EFC54 */'
    ) | Set-Content "$out/server.inc"
    $flags=@('-std=c++17','-Wall','-Werror','-Wno-comment','-DGABI_GAME_BUILD=1','-DGABI_T60=1',
        '-Idecomp/wwhd_src/include','-Idecomp/tools/verify/include',"-I$out")
    & $Compiler @flags -static tests/hybrid_deform.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Saved-vertex fixture compile failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Saved-vertex movement checks failed' }
} finally { Pop-Location }
