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
        'BOOL daPy_lk_c::execute() { const u32 b = gabi::ea(this); const bool freshLanding = false;'
        Export-CutPath '04' '^    if \(t60::dt\(\) != 1.0f && !t60::first_step\(\) && s_lkT60ProcHold.tag.*?^    \}'
        Export-CutPath '04' '^    static hybridLink::cut::Combo combo.*?^    \}'
        Export-CutPath '04' '^    lkT60_procOpen\(.*?;'
        Export-CutPath '04' '^    const bool cutting = .*?^        hybridLink::remainder.begin\(this\);'
        'return true; }'
    } | Set-Content -Encoding UTF8 "$out/cut.inc"
    & $Compiler -static -std=c++20 -O2 -ffp-contract=off -Wall -Wextra -Werror "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_cut_input.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Cut fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Cut input checks failed' }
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
} finally { Pop-Location }
