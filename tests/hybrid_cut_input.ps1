# Link button, execute, J3D and ground cut paths without game assets.
param(
    [string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
    [switch]$NegativeControls
)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-cut-input-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src = 'decomp/wwhd_src'
    function Export-CutPath($unit, $pattern) {
        if ($unit -match '^\d\d$') { $unit = "d/actor/d_a_player_main_$unit" }
        $code = Get-Content "$src/$unit.cpp" -Raw
        $part = [regex]::Matches($code,"(?ms)$pattern")
        if ($part.Count -ne 1) { throw "Cannot isolate $pattern in $unit" }
        $part[0].Value
    }
    & {
        'namespace dScnPly { enum { MODE_GAME = 1 }; }'
        'struct SceneState { int mMode; };'
        'static void reserveSteps(SceneState* i_this) {'
        Export-CutPath d/d_s_play '^    if \(fork60::mode\(\) == 1 && i_this->mMode == dScnPly::MODE_GAME\)\s+wwhd_t60_world60 = 1;(?=\s*#endif\s+if \(!dScnPly_fopOvlpM_IsPeek)'
        '}'
        (Export-CutPath J3DAnimation '^s32 J3DFrameCtrl::checkPass\(.*?^\}') -replace 'J3DFrameCtrl::','Playback::'
        (Export-CutPath d/d_s_play '^s8 dScnPly::dScnPly_ply_c::calcPauseTimer\(.*?^\}') -replace 'dScnPly::dScnPly_ply_c::',''
        'static bool menu,overlay;'
        'static bool dMenu_flag(){ return menu; }'
        'static bool fopAc_t60_isPause(){ return overlay; }'
        'struct PausedActor { unsigned mBsPcId; };'
        'static bool actorPause(unsigned id){ PausedActor a{id}; auto* actor=&a; const bool ret=true;'
        Export-CutPath f_op/f_op_actor '^        if \(dMenu_flag\(\) \|\| fopAc_t60_isPause\(\)\) \{.*?^        \}'
        'return false; }'
        'static void finishPhysicalStep() {'
        Export-CutPath f_ap/f_ap_game '^    if \(fork60::mode\(\) == 1\).*?t60_step_counter_advance\(\);'
        '}'
        # Flat +Z, no foot blend, gravity or external movement.
        'void daPy_lk_c::posMoveFromFootPos() {'
        '    const float dt=t60::dt(); speedF=mNormalSpeed; speed.z=speedF;'
        Export-CutPath '03' '^    if \(dt != 1\.0f\) \{\s*/\* true60 \(the per-step movement rule\).*?^        const f32 p\[3\].*?;'
        '        double v[3]={0,0,mv->z*dt};'
        Export-CutPath '03' '^        f32 q\[3\];\s*/\* true60 \(d_a_player_posadd_t60.h\).*?^    \} else \{.*?^    \}'
        Export-CutPath '04' '^    mOldSpeed.copy\(speed\);'
        '}'
        (Export-CutPath J3DAnimation '^namespace j3d_t60 \{.*?^void J3DFrameCtrl::update\(\) \{.*?^\}') -replace 'void J3DFrameCtrl::update','void Playback::update'
        Export-CutPath SSystem/SComponent/c_lib '^#define T60_SMOOTH\(.*?^    \}'
        Export-CutPath SSystem/SComponent/c_lib '^f32 cLib_addCalc\(be<f32>\* pValue.*?^\}'
        'void daPy_lk_c::animeUpdate() {'
        Export-CutPath '01' '^    const bool cutPlay = .*?^    \}\s*(?=fcpy_l\(underPack0)'
        Export-CutPath '01' '^        if \(!lkT60_anmSetPending\(gabi::ea\(&mFrameCtrlUpper\[0\]\)\)\) \{.*?^        \}\s*(?=fcpy_l\(upperPack0)'
        '}'
        'void daPy_lk_c::setStickData() {'
        Export-CutPath '03' '^    mItemTrigger = 0;.*?^    mOldItemButton = old;'
        '        u8 bVar2 = buttonMode; [[maybe_unused]] bool bVar1 = false;'
        Export-CutPath '03' '^        if \(CPad_CHECK_TRIG_B\(0\)\) \{.*?^        \}\s*(?=if \(CPad_CHECK_TRIG_A)'
        Export-CutPath '03' '^        if \(CPad_CHECK_HOLD_B\(0\).*?^        \}'
        '}'
        'BOOL daPy_lk_c::checkNextActionFromButton() {'
        Export-CutPath '03' '^    if \(!checkEquipAnime\(\) && !LinkActionCheckPlayerGuard\(this\)\) \{\s+if \(!LK_checkCurse\(\)\) \{\s+u16 eq = mEquipItem;\s+if \(eq == LinkActionConstants::daPyItem_SWORD_e\) \{.*?^            \}(?= else if \(eq == LinkActionConstants::daPyItem_BOKO_e)'
        '        } } return false; }'
        Export-CutPath '02' '^BOOL daPy_lk_c::procCutF_init\(.*?^\}'
        Export-CutPath '08' '^static inline bool lk_checkParry\(.*?^BOOL daPy_lk_c::procCutL\(\) \{.*?^\}'
        Export-CutPath '08' '^static inline BOOL lk_procCutExA\(.*?^BOOL daPy_lk_c::procCutExA\(\) \{.*?^\}'
        Export-CutPath '08' '^BOOL daPy_lk_c::procCutKesa\(\) \{.*?^\}'
        'BOOL daPy_lk_c::execute() { const u32 b = gabi::ea(this); const bool freshLanding = false, liveTerrain = false;'
        Export-CutPath '04' '^    if \(t60::dt\(\) != 1.0f && !t60::first_step\(\) && s_lkT60ProcHold.tag.*?^    \}'
        Export-CutPath '04' '^    static hybridLink::cut::Combo combo.*?^    \}'
        Export-CutPath '04' '^    lkT60_procOpen\(.*?;'
        Export-CutPath '04' '^    const bool cutting = .*?^        hybridLink::remainder.begin\(this\);'
        'return true; }'
    } | Set-Content -Encoding UTF8 "$out/cut.inc"
    & $Compiler -static -std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Werror "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_cut_input.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Cut fixture compilation failed' }
    & "./$out/check.exe"
    $failed = $LASTEXITCODE
    if ($NegativeControls) {
        foreach ($key in 'early','lost','double','expiry','window') {
            # Keep expected failures out of the calling suite's $LASTEXITCODE.
            $start = [Diagnostics.ProcessStartInfo]::new((Resolve-Path "$out/check.exe").Path, $key)
            $start.UseShellExecute = $false
            $start.RedirectStandardOutput = $true
            $test = [Diagnostics.Process]::Start($start)
            try {
                $result = $test.StandardOutput.ReadToEnd().Trim()
                $test.WaitForExit()
                if ($test.ExitCode -ne 1 -or $result -ne "Detected $key") { throw "Unexpected $key result. $result" }
            } finally { $test.Dispose() }
            Write-Output $result
        }
    }
    if ($failed) { throw 'Cut input checks failed' }
} finally { Pop-Location }
