# Offline: compile the actual countdown, sensing and decision paths.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-enemy-opportunities'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src = 'decomp/wwhd_src'
    function Export-EnemyRegion($file, $begin, $end = '^\}') {
        $body = Get-Content "$src/$file" -Raw
        $region = [regex]::Matches($body, "(?ms)$begin.*?$end")
        if ($region.Count -ne 1) { throw "Cannot isolate $begin in $file" }
        $line = $body.Substring(0, $region[0].Index).Split([char]10).Length
        '#line {0} "{1}"' -f $line,$file
        $region[0].Value
    }
    # Keep the real hit-bit and no-actor gates, supplying the actor lookup.
    Export-EnemyRegion 'd/d_cc_d.cpp' '^u32 CollisionHD::dCcD_GObjInf::ChkTgHit\(\)' |
        ForEach-Object { $_.Replace('CollisionHD::dCcD_GObjInf::','') } |
        Set-Content "$out/target.inc" -Encoding UTF8
    $tn = 'd/actor/d_a_tn.cpp'
    $bk = 'd/actor/d_a_bk_move.cpp'
    $mo = 'd/actor/d_a_mo2_move.cpp'
    & {
        'static void finishPhysicalStep() {'
        Export-EnemyRegion 'f_ap/f_ap_game.cpp' '^    if \(fork60::mode\(\) == 1\)' 't60_step_counter_advance\(\);'
        '}'
        Export-EnemyRegion 'include/d/actor/d_a_bk_t60.h' '^static inline bool bk_t60_first\(' '^static inline bool bk_t60_end\(\)[^\r\n]+'
        Export-EnemyRegion 'include/d/actor/d_a_bk_t60.h' '^static inline void bk_t60_mark_set\(' '^static inline bool bk_t60_pending\(.*?^\}'
        Export-EnemyRegion 'include/d/actor/d_a_bk_t60.h' '^template <class T> static inline uint64_t bk_t60_ai_state\(' '^template <class T> static inline bool bk_t60_ai_held\(.*?^\}'
        Export-EnemyRegion 'include/d/actor/d_a_bk_t60.h' '^static inline bool bk_t60_last_call_once\('
        Export-EnemyRegion 'd/actor/d_a_bk_exec.cpp' '^struct BkT60CalcWords' '^struct BkT60CalcPublish.*?^\};'
        Export-EnemyRegion 'include/d/actor/d_a_tn_t60.h' '^static inline bool tn_t60_xdecide\(' '\}'
        Export-EnemyRegion $tn '^static void decrementShort\('
        Export-EnemyRegion $tn '^struct TnT60Sense \{' '(?=^    const f32 radiusOffset = 80\.0f;)'
        '}'
        Export-EnemyRegion $tn '^static void tn_beginCombatAttack\(' '^static bool tn_combatRangeTransition\(.*?^\}'
        'static bool dodge(tn_class* actor) { const float one=1; const bool incoming=false; auto* player=&linkActor;'
        Export-EnemyRegion $tn '^    if \(!tn_t60_xdecide\(\)\) return false; /\* true60: reads Link.s cut / lock-on' '(?=^    const u32 thrown)'
        Export-EnemyRegion $tn '^    const u32 playerAttention = gabi::ea\(dComIfGp_get\(\)\) \+ 0x5804u;' '^}'
        'void dodgeCount(tn_class* actor) {'
        Export-EnemyRegion $tn '^    fork60::enemy::countHit\(actor->mBsPcId, actor->mNoDamageTimer' ';'
        '}'
        'float exposed(tn_class* actor) { gabi::Local<cXyz> headCenter,bodyCenter;'
        Export-EnemyRegion $tn '^    \*bodyCenter = actor->current.pos;' '(?=^    if \(static_cast<s16>\(actor->mDamageReaction.mAction\) == ACTION_DEFENCE)'
        'return bodyCenter->y; }'
        Export-EnemyRegion $tn '^struct DamageSetup \{' '\};'
        'DamageSetup readBody(tn_class* actor) { DamageSetup state{}; u32 a=gabi::ea(actor); gabi::Local<Damage> info;'
        Export-EnemyRegion $tn '^    if \(!bk_t60_first\(\)\) \{\s+if \(bk_t60_pending\(&actor->mDefenceSph\)' '(?=^    if \(tn_abi::checkTargetHit\(reinterpret_cast<void\*>\(&actor->mDefenceSph\)\) != 0\) \{)'
        Export-EnemyRegion $tn '^    if \(static_cast<s16>\(actor->mNoDamageTimer\) != 0\) return state;' '^}'
        'void shield(bk_class* i_this) {'
        Export-EnemyRegion 'd/actor/d_a_bk_exec.cpp' '^    dComIfG_Ccsp_Set\(&i_this->mDefenceSph\);' '(?=^    /\* true60: one collision Move)'
        '}'
        'void defend(bk_class* i_this) {'
        Export-EnemyRegion 'd/actor/d_a_bk_fight.cpp' '^        i_this->mDefenceSph.SetR\(60.0f\);' 'mShieldPos\);'
        '}'
        'void readGuard(bk_class* i_this) { bool r26=false; auto* actor=i_this; gabi::Local<cXyz> sp38; gabi::Local<Damage> atInfo; int r28=0;'
        Export-EnemyRegion 'd/actor/d_a_bk_exec.cpp' '^    const auto guard = fork60::enemy::GuardRead' '(?=^        gabi::Local<csXyz> sp18;)'
        '}'
        Export-EnemyRegion 'd/actor/d_a_bk_exec.cpp' '^    if \(i_this->mNoHitTimer == 0 &&' '(?=^            // HD: ice and light arrow)'
        Export-EnemyRegion 'd/actor/d_a_bk_exec.cpp' '^            s8 health = actor->health;' 'atInfo->mpActor = cc_at_check\(actor, atInfo\);'
        '(void)health; } } }'
        $exec = 'd/actor/d_a_mo2_exec.cpp'
        Export-EnemyRegion $exec '^struct Mo2GuardPose' '^static void mo2_guard_center\(.*?^\}'
        'void guardPose(mo2_class* i_this) {'
        Export-EnemyRegion $exec '^    dComIfG_Ccsp_Set\(&i_this->mDefenseSph\);' 'mo2_guard_center\(i_this\);'
        '}'
        'void spear(mo2_class* i_this) { if (i_this->mDamageReaction.mAction==ACTION_DEFENCE) {'
        Export-EnemyRegion 'd/actor/d_a_mo2.cpp' '^        i_this->mDefenseSph.SetR\(62.5f\);' 'mSpearShaftPos\);'
        '} else if (i_this->mDamageReaction.mAction==ACTION_OSHI) {'
        Export-EnemyRegion 'd/actor/d_a_mo2.cpp' '^        i_this->mDefenseSphPos.copy\(i_this->mSpearShaftPos\);\s+i_this->mDefenseSph.SetR\(87.5f\);' '\r?$'
        '} }'
        'int readGuard(mo2_class* i_this) { auto* actor=i_this; gabi::Local<MoDamage> atInfo; int iVar12=0;'
        Export-EnemyRegion $exec '^    const auto guard = fork60::enemy::GuardRead' '(?=^        gabi::Local<csXyz> local_68;)'
        Export-EnemyRegion $exec '^        if \(!guard.active\) return 0;' '(?=^        /\* HD: ChkAtType tests)'
        Export-EnemyRegion $exec '^        s8 hp = actor->health;' 'atInfo->mpActor = cc_at_check\(actor, atInfo\);'
        '(void)hp; } return iVar12; }'
        'void count(tn_class* actor) { if (bk_t60_first()) {'
        Export-EnemyRegion $tn '^        fork60::enemy::beforeCount' 'decrementShort\(&timer\);'
        '} }'
        # Stable strafe, including the mode expiry gate and the dispatch tail.
        'enum class tn_combat_step { checkRange, checkObstacles, beginAttack };'
        Export-EnemyRegion $tn '^struct TnT60Tail' '^static void tn_t60_tail_held\(.*?^\}'
        'tn_combat_step strafe(tn_class* actor) { const float one = 1; switch(actor->mDamageReaction.mMode) {'
        Export-EnemyRegion $tn '^    case 3:\r?\n        cLib_addCalc2\(&actor->speedF, static_cast<f32>\(l_tnHIO.mFightStepSpeed' 'break;'
        'default: CHECK(false);'
        Export-EnemyRegion $tn '^    \}\r?\n    return actor->mDamageReaction.mMode < 3'
        'void fight(tn_class* actor) { auto phase = strafe(actor); auto* player = &linkActor;'
        Export-EnemyRegion $tn '^    tn_t60_tail_note\(actor, phase\);' '(?=^        if \(tn_combatDefensiveReaction)'
        '} }'
        Export-EnemyRegion $bk '^struct BkT60Sense' '^static void bk_t60_sense\(.*?^\}'
        Export-EnemyRegion $bk '^static inline BOOL search_target\('
        'void sense(bk_class* i_this) { auto* actor = i_this;'
        Export-EnemyRegion $bk '^        search_target\(i_this\);' 'bk_t60_sense\(i_this\);'
        '}'
        Export-EnemyRegion 'd/actor/d_a_bk.cpp' '^BOOL daBk_player_bg_check\(' '^BOOL daBk_player_view_check\(.*?^\}'
        Export-EnemyRegion 'd/actor/d_a_bk_fight.cpp' '^static bool bk_pursuit_eye\('
        'void pursuit(bk_class* i_this, uint64_t t60Entry) {'
        Export-EnemyRegion 'd/actor/d_a_bk_fight.cpp' '^    /\* true60 \(the 30 Hz timer rule\): the push-back count' '(?=^    if \(i_this->mHoldWeapon == 0 && daBk_wepon_view_check)'
        '}'
        'void guardHome(bk_class* i_this) { auto* actor=i_this; const bool t60Held=bk_t60_ai_held(i_this);'
        Export-EnemyRegion $bk '^    if \(!t60Held && \(i_this->mType == 4' '^    \}'
        '}'
        Export-EnemyRegion $bk '^static inline void jyunkai_notice\('
        Export-EnemyRegion $bk '^static inline void stand_sight\('
        'void stand_sight(tn_class* actor) { const float one=1, rangeScale=10; const u32 base=1;'
        Export-EnemyRegion $tn '^    if \(static_cast<s16>\(actor->mCountDownTimers\[2\]\) == 0 && actor->mDamageReaction.mMode != 20' '^    \}'
        '}'
        'void patrol(tn_class* actor) { const u32 reaction=0, base=1; int pathDriven=actor->mHasWepon;'
        Export-EnemyRegion $tn '^    if \(pathDriven != 0 \|\| actor->mWeponSearchGaveUp != 0\) \{' '^    \}'
        '}'
        Export-EnemyRegion $mo '^static inline bool has_weapon\('
        'void patrol(mo2_class* i_this) { const int iVar6=0;'
        Export-EnemyRegion $mo '^  if \(has_weapon\(i_this\)\) \{\r?\n    if \(\(bk_t60_end' '^  \}'
        '}'
        Export-EnemyRegion $mo '^struct Mo2T60Sense' '^static void mo2_t60_sense\(.*?^\}'
        'void sense(mo2_class* i_this) {'
        Export-EnemyRegion $mo '^    gabi::Local<cXyz> local_20;\r?\n    const bool t60Sound' 'mo2_t60_sense\(i_this, t60Sound\);'
        '}'
        foreach ($name in 'bk','mo2') {
            $move = if ($name -eq 'bk') { 'd/actor/d_a_bk_fight.cpp' } else { $mo }
            "void count($($name)_class* i_this) { if (bk_t60_first()) {"
            Export-EnemyRegion "d/actor/d_a_$($name)_exec.cpp" '^            fork60::enemy::beforeCount' '(?=^            if \(i_this->mSideStepWait)'
            '} }'
            "void fight($($name)_class* i_this) {"
            Export-EnemyRegion $move '^ +if \(i_this->\w+\.mMode >= 3 && i_this->mSideStepTimer <= 2\)' '(?=^ +/\* true60 \(the per-step chance rule)'
            '} }'
        }
    } | Set-Content "$out/decisions.inc" -Encoding UTF8
    & $Compiler -std=c++20 -static -ffp-contract=off -Wall -Wextra -Werror -DGABI_GAME_BUILD=1 "-I$out" -isystem "$src/include" -isystem decomp/tools/verify/include tests/hybrid_enemies.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Enemy test compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Enemy tests failed' }
} finally {
    Pop-Location
}
