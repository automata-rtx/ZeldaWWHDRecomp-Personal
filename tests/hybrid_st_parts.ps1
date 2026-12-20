# Offline guest-memory fixture. No assets, emulator or desktop build.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
# Inspect each exit status below, including when invoked by a stricter parent.
$PSNativeCommandUseErrorActionPreference = $false
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-st-parts'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src = 'decomp/wwhd_src'
    $actor = Get-Content "$src/d/actor/d_a_st.cpp" -Raw
    $actor = $actor -replace '(?s)(static St(?:SphereSource|PartModelIndices|CollisionJoints) \w+) = \{.*?;', '$1;'
    $actor = $actor.Replace('static HIO_c l_HIO;', 'static auto& l_HIO = *gabi::at<HIO_c>(0x38000);')
    $actor = $actor.Replace('static StCollisionJoints cc_j_no;', 'static auto& cc_j_no = *gabi::at<StCollisionJoints>(0x38100);')
    # Only the decorative hair chain needs a render-allocated line array.
    $actor = $actor.Replace('ke_control(i_this);','(void)i_this;')
    $actor = $actor.Replace('using namespace Stalfos;', '')
    $actor | Set-Content "$out/parts.inc" -Encoding utf8
    function Read-PartsCode([string]$code, [string]$pattern) {
        $matchesFound = [regex]::Matches($code,"(?ms)$pattern")
        if ($matchesFound.Count -ne 1) { throw "Cannot isolate $pattern" }
        $matchesFound[0].Value
    }
    $terrain = Get-Content "$src/d/d_bg_s_acch.cpp" -Raw
    & {
        '#include "d/d_bg_s_acch.h"'
        'namespace d_bg_s_acch_cpp {'
        Read-PartsCode $terrain '^static constexpr f32 G_CM3D_F_INF.*?;'
        Read-PartsCode $terrain '^static inline void SetExtChk_GndRoof\(.*?^\}'
        Read-PartsCode $terrain '^void AcchRead::GroundCheckInit\(.*?^\}'
        Read-PartsCode $terrain '^void AcchRead::GroundCheck\(.*?^\}'
        '}'
    } | Set-Content "$out/terrain.inc" -Encoding utf8
    $utility = Get-Content "$src/d/d_cc_uty.cpp" -Raw
    Read-PartsCode $utility '^#include "d/d_cc_uty.h".*?^fopAc_ac_c\* cc_at_check\(.*?^\}' |
        Set-Content "$out/damage.inc" -Encoding utf8
    $server = Get-Content "$src/SSystem/SComponent/c_cc_s.cpp" -Raw
    & {
        foreach ($method in 'Set','ClrAtHitInf','ClrTgHitInf','ChkNoHitAtTg','SetAtTgCommonHitInf','ChkAtTg') {
            Read-PartsCode $server "^(?:u32|void) cCcSState::$method\([^;{]*\) \{.*?^\}"
        }
    } | Set-Content "$out/parts-server.inc" -Encoding utf8
    $cuts = Get-Content "$src/d/actor/d_a_player_main_02.cpp" -Raw
    $jump = Get-Content "$src/d/actor/d_a_player_main_08.cpp" -Raw
    $dispatch = Get-Content "$src/d/actor/d_a_player_main_04.cpp" -Raw
    & {
        Read-PartsCode $cuts '^void daPy_lk_c::setAtParam\(.*?^\}'
        Read-PartsCode $cuts '^void daPy_lk_c::setAtCpsSpl\(.*?^\}'
        # Sword branch, entry window and next procedure dispatch. Omit effects and equipment alternatives.
        Read-PartsCode $cuts '^void daPy_lk_c::setJumpCutAtParam\(\).*?^    \}(?= else if)'
        '}'
        Read-PartsCode $jump '^BOOL daPy_lk_c::procJumpCut\(\).*?return procJumpCutLand_init\(\);\s+\}'
        'return FALSE; }'
        'void daPy_lk_c::land() {'
        Read-PartsCode $jump '^    Link08_commonProcInit\(this, Link08::daPyProc_JUMP_CUT_LAND_e\);'
        Read-PartsCode $jump '^    Link08_setSingleMoveAnime\(this, Link08::ANM_JATTACKLAND,.*?^        setResetFlg0\(resetFlg0\(\) \| 2\);'
        Read-PartsCode $jump '^        Link08_setJumpCutAtParam\(this\);.*?^    \}'
        '}'
        Read-PartsCode $jump '^BOOL daPy_lk_c::procJumpCutLand\(\).*?^\}'
        'void daPy_lk_c::turn() {'
        Read-PartsCode $cuts '^    commonProcInit\(player02::daPyProc_CUT_TURN_e\);'
        Read-PartsCode $cuts '^        if \(LK_checkNormalSwordEquip\(\)\) \{\s+m35A4 = 180\.0f;.*?^        \}(?=\s+setBlurPosResource)'
        Read-PartsCode $cuts '^    player02::cutState\(this\)->mCutType = player02::CUT_TYPE_CUT_TURN;[^\r\n]*'
        '}'
        'void daPy_lk_c::spinWindow() { auto* frameCtrl=mFrameCtrlUnder;'
        Read-PartsCode $jump '^    if \(frameCtrl->getFrame\(\) >= 3.0f && frameCtrl->getFrame\(\) < 18.5f\).*?^        setResetFlg0\(resetFlg0\(\) \| 2\);'
        '} }'
        'bool daPy_lk_c::dispatch() {'
        Read-PartsCode $dispatch '^    if \(t60::dt\(\) != 1.0f && !t60::first_step\(\) && s_lkT60ProcHold.tag.*?^    \}'
        '    const bool freshLanding=false, cutting=false;'
        Read-PartsCode $dispatch '^    if \(lk_t60FirstExec\(\) \|\| freshLanding \|\| cutting .*?\{'
        '        return true; } return false; }'
    } | Set-Content "$out/jump.inc" -Encoding utf8
    $flags = @('-std=c++20','-O2','-ffp-contract=off','-funsigned-char','-DGABI_GAME_BUILD=1',
        '-DGABI_T60=1','-Wno-invalid-offsetof','-ffunction-sections','-Wl,--gc-sections',
        "-I$out",'-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    & $Compiler @flags -static tests/hybrid_st_parts.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Parts fixture compilation failed' }
    & "./$out/check.exe"
    $failed = $LASTEXITCODE -ne 0
    foreach ($control in 'gravity','duplicate','stuck-recall','stale-upper','carry',
                          'death-phase','late-jump','last-hit','kick','launch','replay','stolen') {
        $result = & "./$out/check.exe" $control 2>&1
        if ($LASTEXITCODE -ne 1 -or "$result" -notmatch "detected $control ") {
            $failed = $true
            Write-Warning "Control $control failed: $result"
            continue
        }
        Write-Output "Rejected $control"
    }
    if ($failed) { throw 'Parts fixture failed' }
    $global:LASTEXITCODE = 0
} finally { Pop-Location }
