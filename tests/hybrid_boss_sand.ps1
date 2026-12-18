# Standalone Molgera production paths with synthetic guest memory and resources.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $src='decomp/wwhd_src'
    $out="build/hybrid_boss_sand-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $flags=@('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-ffp-contract=off',
             '-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    & $Compiler @flags -fsyntax-only "$src/d/actor/d_a_bwdg.cpp" "$src/d/actor/d_a_bwd_execute.cpp" "$src/d/actor/d_a_bwds_exec.cpp"
    if ($LASTEXITCODE) { throw 'Molgera actor syntax failed' }
    function Export-MolgeraPath([string]$unit,[string]$pattern) {
        $body=[regex]::Matches((Get-Content "$src/$unit.cpp" -Raw),"(?ms)^$pattern.*?^\}")
        if ($body.Count -ne 1) { throw "Cannot isolate $pattern in $unit" }
        $body[0].Value
    }
    & {
        Export-MolgeraPath d/d_bg_w_sv 'void dBgWSv::CopyBackVtx\('
        # In game builds the source rewriter places this address-taken local on the guest stack.
        (Export-MolgeraPath d/d_bg_w_hf 'void dBgWHf::CalcPlane\(').Replace('cXyz normal;', 'gabi::Local<cXyz> slotNormal; cXyz& normal=*slotNormal.get();')
        Export-MolgeraPath SSystem/SComponent/c_lib '#define T60_SMOOTH2\(.*?^void cLib_addCalc2\(' |
            ForEach-Object { $_ -replace '(?ms)^#define T60_STEP.*?(?=^void cLib_addCalc2\()', '' }
    } | Set-Content "$out/terrain.inc"
    & {
        Export-MolgeraPath d/actor/d_a_bwdg 'static void wave_cont\('
        Export-MolgeraPath d/actor/d_a_bwdg 'static bool bwdgOwner\('
        Export-MolgeraPath d/actor/d_a_bwdg 'static bool bwdgPhysical\('
        Export-MolgeraPath d/actor/d_a_bwdg 'static BOOL daBwdg_Execute\('
    } | Set-Content "$out/sand.inc"
    Export-MolgeraPath d/actor/d_a_bwds_exec 'static inline void hook_chance\(' | Set-Content "$out/bounce.inc"
    & {
        Export-MolgeraPath d/actor/d_a_bwds_exec 'static inline void pos_move\('
        $ug=Export-MolgeraPath d/actor/d_a_bwds_exec 'static inline void ug_move\('
        'static void activeJump(bwds_class* i_this) { fopAc_ac_c* actor=i_this; switch ((s16)i_this->mMode) {'
        [regex]::Match($ug,'(?ms)^    case 2:.*?(?=^    case 4:)').Value
        '} pos_move(i_this,0); }'
    } | Set-Content "$out/jump.inc"
    & {
        Export-MolgeraPath d/actor/d_a_bwd_execute 'static void damage_check\('
        Export-MolgeraPath d/actor/d_a_bwd_execute 'static void molgeraHit\('
        Export-MolgeraPath d/actor/d_a_bwds_exec 'static inline void damage_check\('
        $srcText=Get-Content "$src/d/actor/d_a_bwds_exec.cpp" -Raw
        $start=$srcText.IndexOf('struct LarvaStep :')
        $end=$srcText.IndexOf('    t60w::Guard<bwds_class>', $start)
        $srcText.Substring($start,$end-$start).Replace('a.mpMorf->play(&a.eyePos,0,0);','++frames;')
        '    return FALSE; }'
    } | Set-Content "$out/impact.inc"
    & $Compiler @flags -static -O2 -UNDEBUG "-I$out" tests/hybrid_boss_sand.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Molgera fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw "Molgera fixture failed with exit code $LASTEXITCODE" }
} finally { Pop-Location }
