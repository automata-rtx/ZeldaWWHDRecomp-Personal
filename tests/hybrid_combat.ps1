# Guest-free combat tests with production attack readers and registration.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-combat-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src = 'decomp/wwhd_src'
    function Export-CombatRegion($file, $pattern) {
        $path = if ($file.EndsWith('.h')) { "$src/include/d/actor/d_a_$file" } else { "$src/d/actor/d_a_$file.cpp" }
        $source = Get-Content $path -Raw
        $found = [regex]::Matches($source, "(?ms)$pattern")
        if ($found.Count -ne 1) { throw "Cannot isolate $pattern in $file" }
        $found[0].Value
    }
    & {
        Export-CombatRegion 'mo2_move' '^static inline fopAc_ac_c \*yari_hit_check\(.*?^\}'
        Export-CombatRegion 'bk_fight' '^struct BkT60AtStart .*?^\};'
        Export-CombatRegion 'bk_fight' '^std::unordered_map<u32, BkT60AtStart>.*?;'
        Export-CombatRegion 'bk_fight' '^static u32 bk_at_kind.*?^static s32 bk_attack_AP.*?;'
        Export-CombatRegion 'bk' '^static s8 joint_check.*?;'
        'void jointP(bk_class* i_this, int jntNo) {'
        'auto* model=i_this->mpMorf->getModel();'
        Export-CombatRegion 'bk' '^        int r30 = joint_check\[jntNo\];.*?^        \}'
        '}'
        Export-CombatRegion 'bk_fight' '^static Vec3f bk_half_tip.*?^\}'
        Export-CombatRegion 'bk_fight' '^static inline void bk_t60_at_frame_start.*?^\}'
        Export-CombatRegion 'bk_fight' '^static inline bool bk_t60_at_start_eye.*?^\}'
        Export-CombatRegion 'bk_fight' '^static inline fopAc_ac_c\* yari_hit_check\(.*?^\}'
        'void bkStrike(bk_class* i_this, fopAc_ac_c* player, f32 attackPrev, f32 attackEnd) {'
        Export-CombatRegion 'bk_fight' '^    i_this->mWeaponSph.SetAtAtp\(bk_attack_AP.*?;'
        Export-CombatRegion 'bk_fight' '^    fopAc_ac_c\* hitActor = yari_hit_check.*?^        \} (?=else if \(fpcM_GetName)'
        '    } }'
        Export-CombatRegion 'cc_exec' '^static std::unordered_map<cc_class\*, fork60::enemy::Pose>.*?^\}'
        Export-CombatRegion 'tn' '^struct TnT60WeponMtx \{.*?^std::unordered_map<u32, TnT60WeponMtx>.*?;'
        Export-CombatRegion 'tn' '^static inline void tn_t60_wepon_mtx_keep.*?^fopAc_ac_c\* wepon_hit_check\(.*?^\}'
        Export-CombatRegion 'bk_t60.h' '^static inline bool bk_t60_frame_is\(.*?^\}'
        Export-CombatRegion 'tn_t60.h' '^static inline bool tn_t60_frame_is\(.*?^\}'
        Export-CombatRegion 'tn' '^static f32 tn_lungeFrame.*?^\}'
        'void lunge(tn_class* actor, float one=1) {'
        Export-CombatRegion 'tn' '^static bool tn_attackAnimation\(.*?^    if \(decay\) cLib_addCalc0.*?;' |
            ForEach-Object { $_.Substring($_.IndexOf('const u32 base')) }
        '}'
        'fopAc_ac_c* tnStrike(tn_class* actor, fopAc_ac_c* player, float acceleration=5, float one=1) {'
        'u32 body;'
        Export-CombatRegion 'tn' '^    fopAc_ac_c\* hit = wepon_hit_check\(actor\);.*?^    \}'
        'return hit; }'
        Export-CombatRegion 'player_main_03' '^struct DamageRecovery \{.*?^\};'
        'void recover(be<s16>& mDamageWaitTimer, u32 mBsPcId, unsigned mModeFlg, int hit) {'
        Export-CombatRegion 'player_main_03' '^    auto recovery = DamageRecovery.*?mDamageWaitTimer = t;'
        '} if (hit) mDamageWaitTimer = hit; }'
        'bool eligible(int proc, unsigned mModeFlg, int mDamageWaitTimer) {'
        Export-CombatRegion 'player_main_04' '^    if \(\(mModeFlg & LinkCollisionConstants::ModeFlg_DAMAGE\).*?mDamageWaitTimer != 0\) \{'
        'return false; } return true; }'
        Export-CombatRegion 'player_main' '^BOOL daPy_lk_c::checkSuccessGuard\(.*?^\}'
        'int daPy_lk_c::receive(unsigned spl, unsigned damage) {'
        Export-CombatRegion 'player_main_03' '^            freeRopeItem\(\);\s+freeHookshotItem\(\);\s+if \(!checkSuccessGuard\(spl\)\).*?setDamagePoint\(.*?;'
        Export-CombatRegion 'player_main_03' '^                if \(spl == 7 \|\| spl == 2.*?^                setDashDamage\(\);'
        '                return 0;'
        Export-CombatRegion 'player_main_03' '^            \} else \{\s+u32 se = LinkMotionApi::getTgHitObjSe.*?procGuardSlip_init\(\);\s+\}'
        '}'
    } | Set-Content "$out/combat.inc" -Encoding UTF8
    $flags = @('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-ffp-contract=off',
               '-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    $actors = 'mo2_move','cc_exec','bk_fight','bk_exec','tn' | ForEach-Object { "$src/d/actor/d_a_$_.cpp" }
    & $Compiler @flags -fsyntax-only @actors "$src/SSystem/SComponent/c_cc_s.cpp"
    if ($LASTEXITCODE) { throw 'Enemy syntax check failed' }
    & $Compiler @flags -Wall -Wextra -Werror -static -UNDEBUG "-I$out" tests/hybrid_combat.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Combat compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Combat checks failed' }
} finally { Pop-Location }
