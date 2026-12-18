# Offline Ganondorf decision and process-list fixture. No game data needed.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid_boss_king-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    function Export-KingBody($unit, $pattern) {
        $source = Get-Content "decomp/wwhd_src/$unit.cpp" -Raw
        $found = [regex]::Matches($source, "(?ms)$pattern")
        if ($found.Count -ne 1) { throw "Could not isolate $pattern in $unit" }
        $found[0].Value
    }
    & {
        Export-KingBody d/actor/d_a_gnd '^void\* shot_s_sub\(.*?^\}'
        Export-KingBody d/actor/d_a_gnd '^BOOL checkGround\([^\n]+'
    } | Set-Content "$out/king_predicate.inc"
    & {
        Export-KingBody SSystem/SComponent/c_tag_iter '^void\* cTgIt_JudgeFilter\(.*?^\}'
        Export-KingBody SSystem/SComponent/c_node_iter '^void\* cNdIt_Judge\(.*?^\}'
        Export-KingBody SSystem/SComponent/c_list_iter '^void\* cLsIt_Judge\(.*?^\}'
        Export-KingBody SSystem/SComponent/c_tree_iter '^void\* cTrIt_Judge\(.*?^\}'
        Export-KingBody f_pc/f_pc_layer_iter '^void\* fpcLyIt_AllJudge\(.*?^\}'
        Export-KingBody f_pc/f_pc_executor '^base_process_class\* fpcEx_Search\(.*?^\}'
    } | Set-Content "$out/king_search.inc"
    & {
        # Leave out only the collision push and knockback after damage.
        Export-KingBody d/actor/d_a_gnd_move '^static bool kingTrackLink;.*?^\}'
        'static fopAc_ac_c* mv_zelda(){return nullptr;}'
        Export-KingBody d/actor/d_a_gnd_move '^namespace \{.*?^\}\r?$'
        Export-KingBody d/actor/d_a_gnd_move '^void gnd_move\(.*?^    if \(!opening\) moveState\(i_this\).mCheckLightArrows = 1;'
        '}'
    } | Set-Content "$out/king_move.inc"
    & {
        # Inject the collision service's result. Keep the production damage
        # gate, owner lookup, angle, phase and reflection tests.
        Export-KingBody d/actor/d_a_gnd '^    if \(mainFields\(i_this\)->mDamageTimer != 0\)\s+return;'
        '    if (chest) { void* obj = chest;'
        Export-KingBody d/actor/d_a_gnd '^        if \(obj == nullptr\)\s+return;\s+u32 stts = .*?(?=^        if \(!toBody\))'
        '        if (toBody) ++bodyHits; }'
    } | Set-Content "$out/king_chest.inc"
    & {
        # Keep the real wait transition and first physical flight interval.
        Export-KingBody d/actor/d_a_arrow '^BOOL daArrow_c::procWait\(\).*?^\}'
        'void daArrow_c::arrowShooting() { ++launches;'
        Export-KingBody d/actor/d_a_arrow '^    mImpactPos.copy\(current.pos\);\s+f32 xCos.*?(?=^    setArrowShootSe\(\);)'
        '}'
        'BOOL daArrow_c::procMove() {'
        Export-KingBody d/actor/d_a_arrow '^    speedF = 100.0f;'
        '    hybridArrow::advance(this,false,false); return TRUE; }'
    } | Set-Content "$out/king_arrow.inc"
    & {
        # Begin in an uninterrupted BOW_HOLD with no dodge or incoming hit.
        Export-KingBody d/actor/d_a_pz_exec '^static kingStep::Owner pzActive.*?^    if \(opening && demoActorID\) return TRUE;'
        '    if (opening) active.start(this);'
        '    modeAttack(); return TRUE; }'
        'void daPz_c::modeAttack() { s8 anm = mAnm;'
        Export-KingBody d/actor/d_a_pz_mode '^    selectLookTarget\(this\);\s+if \(kingStep::begin\(\)\) return;'
        Export-KingBody d/actor/d_a_pz_mode '^        if \(anm == ANM_BOW_HOLD\) \{.*?^        \}'
        '}'
        'void daPz_c::setAnm(s8 anm,s32,s32) { mAnm = anm;'
        Export-KingBody d/actor/d_a_pz_anm '^        if \(anm == ANM_BOW_SHOOT\) \{.*?^        \}'
        '}'
    } | Set-Content "$out/king_pz.inc"
    & {
        Export-KingBody d/actor/d_a_gnd_exec '^static kingStep::Owner gndActive.*?(?=^    fopAc_ac_c\* player0 = )'
        '    {'
        Export-KingBody d/actor/d_a_gnd_exec '^        const bool reaction = physical.*?(?=^    if \(\(u8\)l_execHIO.mFreeze)'
        '    {'
        Export-KingBody d/actor/d_a_gnd_exec '^        if \(opening\) active.start\(i_this\);.*?(?=^        i_this->mAcch.CrrPos)'
        '    }'
        Export-KingBody d/actor/d_a_gnd_exec '^    /\* the sword.s attack type.*?^        execFields\(i_this\)->mGuardAttackType = 0;'
        '    } return TRUE; }'
    } | Set-Content "$out/king_execute.inc"
    & $Compiler -std=c++20 -static -O2 -UNDEBUG -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 "-I$out" -Itests -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_boss_king.cpp tests/hybrid_boss_king_pz.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Ganondorf offline compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Ganondorf checks failed' }
} finally { Pop-Location }
