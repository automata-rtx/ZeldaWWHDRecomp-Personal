# Offline encounter motion. No game assets or launch.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hybrid_sand_physics-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $actors='decomp/wwhd_src/d/actor'
    $flags=@('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-ffp-contract=off','-Wno-invalid-offsetof',
        '-isystem','decomp/wwhd_src/include','-isystem','decomp/tools/verify/include',
        '-isystem','runtime/include',"-I$out")
    # The normal glue binds both serialized collision templates by address.
    # A raw C++ compiler cannot construct guest-endian fields from literals.
    $pw=Get-Content "$actors/d_a_pw.cpp" -Raw
    $pw -replace '(?s)static PwSphereSource l_sph_src = .*?\};','extern PwSphereSource l_sph_src;' -replace '(?s)static PwCylinderSource l_cyl_src = .*?\};','extern PwCylinderSource l_cyl_src;' | Set-Content "$out/pw.cpp"
    $units=@('bwd','bwd_move','bwd_execute','bwds_exec','bpw','hookshot') | ForEach-Object {"$actors/d_a_$_.cpp"}
    & $Compiler @flags -fsyntax-only @units "$out/pw.cpp"
    if ($LASTEXITCODE) { throw 'Actor syntax' }
    $fast=@('-DGABI_FAST=1','-DGABI_FAST_NE=1','-DGABI_NATIVE_ENTRIES=1',
        '-DGABI_SHARED_TLS=1','-DGABI_SLIM_SCOPE=1','-DGABI_LEAN_ENTRY=1')
    & $Compiler @flags @fast -fsyntax-only "$actors/d_a_bpw.cpp" "$out/pw.cpp"
    if ($LASTEXITCODE) { throw 'Fast Jalhalla/Poe syntax' }
    function Export-SandPhysics([string]$Unit,[string]$Begin,[string]$End) {
        $source=(Get-Content "$actors/d_a_$Unit.cpp" -Raw).Replace("`r`n","`n")
        $start=$source.IndexOf($Begin)
        if ($start -lt 0) { throw "Missing $Unit $Begin" }
        $stop=$source.IndexOf($End,$start)
        if ($stop -lt 0) { throw "Missing $Unit $End" }
        $source.Substring($start,$stop-$start)
    }
    # Use the native target-clear fields and tick gate for both the actor
    # and the simulated collision pass. The public ABI has the same fields.
    & {
        $cc=Get-Content 'decomp/wwhd_src/d/d_cc_d.cpp' -Raw
        foreach ($pattern in '^enum HitFlag .*?;', '^enum dCcG_TgRPrm_e .*?;',
                 '^static inline void subtract_eff_counter\(.*?^\}',
                 '^void CollisionHD::dCcD_GObjInf::ClrTgHit\(\) \{.*?^\}') {
            $part=[regex]::Matches($cc,"(?ms)$pattern")
            if ($part.Count -ne 1) { throw "Cannot extract $pattern" }
            $part[0].Value.Replace('void CollisionHD::dCcD_GObjInf::ClrTgHit() {',
                'static void clearTarget(dCcD_GObjInf& c) { auto& mObjTg=c.mObjTg; auto& mGObjTg=c.mGObjTg;')
        }
    } | Set-Content "$out/target.inc"
    & {
        $bpw=Get-Content "$actors/d_a_bpw.cpp" -Raw
        foreach ($name in 's32 Big_pow_gattai_check','s32 Big_pow_down_check','s32 body_atari_check','static void bpwHammer','void noroi_check') {
            $source=if ($name.StartsWith('s32')) {$pw} else {$bpw}
            $body=[regex]::Matches($source,"(?ms)^$name\([^\r\n]*\) \{.*?^\}")
            if ($body.Count -ne 1) { throw "Missing $name" }
            $body[0].Value
        }
        Export-SandPhysics bpw 'BOOL body_atari_check(bpw_class *i_this) {' '    if (s16(at<bpw_class>(a)->mActionState) != 0x53)'
        '    return FALSE; }'
        Export-SandPhysics bpw 'static void bpwSolid(' '/* inlines wall_HIT_check.'
        Export-SandPhysics bpw 'struct BpwStep :' '/* : inlines kantera_execute'
        Export-SandPhysics bpw 'BOOL daBPW_Execute(bpw_class *i_this) {' '    /* true60: the whole frame'
        '    return 0; }'
        Export-SandPhysics bpw 'static s8 l_healthThreshold[]' 'static BpwHioBank &BpwHio'
        Export-SandPhysics bpw 'static void inc_state(u32 a) {' '/* gouen_maai_sub'
        'static void closeSplit(bpw_class* i_this) { unsigned a=ea(i_this); bool physical=false;'
        Export-SandPhysics bpw "    for (u32 i = 0; i < 10; i++) {`n        // bpwLightTurn owns" '    Local<BpwVecHD> spd, spdOut, cen;'
        '    auto timer = [&](u32 i) -> s16 { return i_this->mSomeCountdownTimers[i]; };'
        Export-SandPhysics bpw '    auto poe = [&](u32 i) -> u32' '    switch (s16(at<bpw_class>(a)->mActionState))'
        '    switch (s16(i_this->mActionState)) {'
        Export-SandPhysics bpw '    case ACTION_STATE_SEPARATE_BUNRI_DOUSA_EXECUTE: {' '    case 0x71: {'
        '    case 0x71: break; } }'
        'static void reform(bpw_class* i_this) { unsigned a=ea(i_this);'
        '    auto set_timer = [&](u32 i, s16 n) { i_this->mSomeCountdownTimers[i]=n; };'
        '    auto timer = [&](u32 i) -> s16 { return i_this->mSomeCountdownTimers[i]; };'
        Export-SandPhysics bpw '    auto poe = [&](u32 i) -> u32' '    switch (s16(at<bpw_class>(a)->mActionState))'
        Export-SandPhysics bpw '        if (u8(at<bpw_class>(a)->mIsReformed) == 0 &&' '        if (u32(at<bpw_class>(a)->mBckFileIdx) == 9)'
        Export-SandPhysics bpw '        if (s16(at<bpw_class>(a)->mPoeMerged) != 0) {' '        at<bpw_class>(a)->mModelOffset.y = 140.f;'
        '}'
        'static void finishMerge(pw_class* actor) {'
        '    u32 a=ea(actor), parameters=0x54000, parent=search_by_id(actor->mJalhallaID);'
        '    Local<be<u32>> found; *found.get()=parent; s16 mode=actor->mMode;'
        '    auto add=[](float x,float y) { return x+y; };'
        Export-SandPhysics pw '    if (mode == 172) {' "// Execute's ordinary movement states."
        Export-SandPhysics pw 'static bool splitPoeHit(' '    t60w::Guard<pw_class>'
        '    return 0; }'
        'static void land(pw_class* actor) {'
        Export-SandPhysics pw '    auto animation = [&](s32 index, f32 blend, u32 loop, s32 sound = -1)' '    auto distance = [&]()'
        '    switch (s16(actor->mMode)) {'
        Export-SandPhysics pw '    case 111:' '    default:'
        '    } }'
        'static void closeCylinder(pw_class* actor, bool readHit) { u32 a=ea(actor); s16 action;'
        Export-SandPhysics pw '    Pw_cCcS_Set(play + 0x26A4, pwAddress(actor, offsetof(pw_class, mCyl)));' '    sandStep::Motion::finish(physical,*actor'
        '}'
    } | Set-Content "$out/actions.inc"
    & $Compiler @flags -static -O2 -UNDEBUG tests/hybrid_sand_physics.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Encounter fixture compile' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Encounter physics' }
} finally { Pop-Location }
