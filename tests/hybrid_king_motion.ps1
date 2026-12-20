# Offline combat micro-scenes. Extract production actors and substitute engine services only.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid_king_motion-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    function Get-KingSource($unit, $pattern) {
        $s=Get-Content "decomp/wwhd_src/d/actor/d_a_$unit.cpp" -Raw
        $m=[regex]::Matches($s,"(?ms)$pattern")
        if($m.Count -ne 1){throw "$unit $pattern"}
        $m[0].Value
    }
    & {
        Get-KingSource gnd '^BOOL checkGround\([^\n]+'
        Get-KingSource gnd '^BOOL player_view_check\(.*?^\}'
        Get-KingSource gnd '^struct Travel .*?^void pos_move\(.*?^\}'
        Get-KingSource gnd '^void attack_last\(.*?^\}'
        Get-KingSource gnd '^void damage\(.*?^\}'
        Get-KingSource gnd '^void defence0\(.*?^\}'
        (Get-KingSource gnd '^struct KingReaction .*?^void damage_check\(.*?^\}') -replace '(\w+(?:->\w+)?)(?:->|\.)GetTgHitObj\(\)', 'sourceObj()'
        Get-KingSource gnd_move '^static inline bool mv_isStop\(.*?^\}'
        Get-KingSource gnd_move '^static bool kingTrackLink;.*?^\}'
        'static fopAc_ac_c* mv_zelda() { return zelda; }'
        Get-KingSource gnd_move '^namespace \{.*?^static inline void attack2\(.*?^\}'
        (Get-KingSource gnd_move '^static inline void mv_pzEnd\(.*?^static inline void attackPZ\(.*?^\}') -replace 'gabi::at<dVibration_c>\(vib\)->StartShock\(.*?;', '++shock;'
        Get-KingSource gnd_move '^void gnd_move\(.*?^\}'
        (Get-KingSource gnd_exec '^static inline void gnd_weponSphUpdate\(.*?^\}') -replace 'sph->mSph.SetC\(&l_inactiveSwordPos\)', 'sph->mSph.mCenter.set(0,-9999,0)' -replace 'sph->SetR\(', 'sph->mSph.mRadius = (' -replace 'sph->SetC\(at\)', 'sph->mSph.mCenter.copy(*at)'
        Get-KingSource gnd_exec '^static kingStep::Owner gndActive.*?(?=^    if \(i_this->demoActorID != 0\))'
        '    {'
        Get-KingSource gnd_exec '^        u8 b3 = .*?(?=^        i_this->mAcch.CrrPos)'
        '        terrain(i_this);'
        '        i_this->mpMorf->mFrameCtrl.mFrame += t60::dt();'
        '    }'
        '    J3DModel* model = nullptr; gabi::Local<cXyz> zero, tmp;'
        Get-KingSource gnd_exec '^    /\* Disable body target.*?^        execFields\(i_this\)->mGuardAttackType = 0;'
        '    } return TRUE; }'
    } | Set-Content "$out/motion.inc"
    & {
        Get-KingSource pz_mode '^namespace \{.*?^\}\s*\}'
        (Get-KingSource pz_mode '^BOOL daPz_c::checkTgHit\(.*?^\}') -replace 'mCyl.GetTgHitAc\(\)', 'source' -replace 'mCyl.GetTgHitObj\(\);', 'hitObject();'
        Get-KingSource pz_mode '^void daPz_c::modeDefend\(.*?^\}'
        Get-KingSource pz_mode '^void daPz_c::modeBackStep\(.*?^\}'
        Get-KingSource pz_mode '^void daPz_c::modeMove\(.*?^\}'
        Get-KingSource pz_mode '^void daPz_c::modeFollow\(.*?^\}'
        Get-KingSource pz_exec '^static kingStep::Owner pzActive.*?^    if \(opening && demoActorID\) return TRUE;'
        Get-KingSource pz_exec '^    const bool readsHit = .*?^    const bool unread = .*?;'
        '    if (mMode==MODE_MOVE) modeMove(); else if (mMode==MODE_FOLLOW) modeFollow(); else if (mMode==MODE_BACK_STEP) modeBackStep(); else if (mMode==MODE_DEFEND) modeDefend(); else if (readsHit) checkTgHit();'
        Get-KingSource pz_exec '^    auto& stride = pzStride;.*?(?=^    if \(mObjAcch.ChkGroundHit\(\))'
        Get-KingSource pz_exec '^    if \(physical\) current.angle.y = stride.yaw;.*?^        setCollision\(30.0f, 130.0f\);'
        '    return TRUE; }'
    } | ForEach-Object { $_ -replace 'cXyz (out|in|flush);','gabi::Local<cXyz> store_$1; auto& $1 = *store_$1;' } | Set-Content "$out/princess.inc"
    # Standalone clang lacks autoglue's bindings for Zelda's data tables.
    foreach($unit in 'pz_exec','pz_mode') {
        $s=Get-Content "decomp/wwhd_src/d/actor/d_a_$unit.cpp" -Raw
        $s=$s -replace '(?m)^static (PzRendererHD l_pzRenderer|PzMaterialNamesStaticHD material_names);',''
        $s=$s -replace '(?s)static PzModeEntryHD mode_tbl\[11\].*?;',''
        $s=$s -replace '(?m)^        \(this->\*mode_tbl.*?;','        (void)0;'
        $s | Set-Content "$out/$unit.cpp"
    }
    $flags=@('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-ffp-contract=off','-Iruntime/include','-Itests',"-I$out",'-isystem','decomp/wwhd_src/include','-isystem','decomp/tools/verify/include')
    & $Compiler @flags -fsyntax-only decomp/wwhd_src/d/actor/d_a_gnd.cpp decomp/wwhd_src/d/actor/d_a_gnd_move.cpp decomp/wwhd_src/d/actor/d_a_gnd_exec.cpp "$out/pz_exec.cpp" "$out/pz_mode.cpp"
    if($LASTEXITCODE){ throw 'Actor syntax check failed' }
    & $Compiler @flags -static -O2 tests/hybrid_king_motion.cpp tests/hybrid_king_princess.cpp -o "$out/check.exe"
    if($LASTEXITCODE){ throw 'Actor fixture compilation failed' }
    & "./$out/check.exe"
    if($LASTEXITCODE){ throw "Actor checks failed $LASTEXITCODE" }
} finally { Pop-Location }
