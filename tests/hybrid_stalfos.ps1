# Synthetic guest memory only. Exercise the actor functions with stubbed engine services.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-stalfos'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src = 'decomp/wwhd_src'
    $actor = Get-Content "$src/d/actor/d_a_st.cpp" -Raw
    # Read the real head, body and mace sources as host constants.
    $header = Get-Content "$src/include/d/actor/d_a_st.h" -Raw
    & {
        foreach ($type in 'StSphereSource','StCollisionJoints') {
            $decl = [regex]::Match($header, "(?ms)^struct $type \{.*?^\};").Value
            $decl -replace 'be<(\w+)>', '$1' -replace $type, "Native$type"
        }
        [regex]::Matches($actor, '(?ms)^static St(?:SphereSource|CollisionJoints) \w+ = \{.*?;') |
            ForEach-Object { $_.Value -replace 'static St','static constexpr NativeSt' }
    } | Set-Content "$out/templates.inc" -Encoding utf8
    $server = Get-Content "$src/SSystem/SComponent/c_cc_s.cpp" -Raw
    $link = Get-Content "$src/d/actor/d_a_player_main.cpp" -Raw
    $gameServer = Get-Content "$src/d/d_cc_s.cpp" -Raw
    $damage = Get-Content "$src/d/actor/d_a_player_main_03.cpp" -Raw
    function Read-StalfosResponse([string]$pattern) {
        $found = [regex]::Matches($damage,"(?ms)$pattern")
        if ($found.Count -ne 1) { throw "Cannot isolate Link combat branch $pattern" }
        $found[0].Value
    }
    & {
        Read-StalfosResponse '^struct DamageRecovery \{.*?^\};'
        'int Receiver::receive(bool hit) {'
        Read-StalfosResponse '^    auto recovery = DamageRecovery.*?mDamageWaitTimer = t;'
        '} if (!hit) return 0; unsigned damage=mStts.m_dmg;'
        Read-StalfosResponse '^    u32 spl;.*?(?=^    if \(mModeFlg & 0x04000000\))'
        Read-StalfosResponse '^            freeRopeItem\(\);\s+freeHookshotItem\(\);\s+if \(!checkSuccessGuard\(spl\)\).*?setDamagePoint\(.*?;'
        Read-StalfosResponse '^                if \(spl == 7 \|\| spl == 2.*?^                setDashDamage\(\);'
        '                return 0;'
        Read-StalfosResponse '^            \} else \{\s+u32 se = LinkMotionApi::getTgHitObjSe.*?procGuardSlip_init\(\);\s+\}'
        '}'
        'int Receiver::procLargeDamage_init(int type,int,int,int) {'
        Read-StalfosResponse '^    mDamageWaitTimer = mDemo\.mDemoMode .*?;'
        'return type; }'
    } | Set-Content "$out/receive.inc" -Encoding utf8
    & {
        foreach ($method in 'ChkShieldFrontRange','ChkShield','CalcTgPlusDmg','SetAtTgGObjInf') {
            $body = [regex]::Match($gameServer, "(?ms)^(?:u32|void) dCcS::$method\([^;{]*\) \{.*?^\}")
            if (!$body.Success) { throw "Cannot isolate dCcS::$method" }
            $body.Value.Replace('dCcS::','').Replace('dCcD_GStts::Stts_NoActor_e','noActor').Replace('cXyz delta;', 'auto& delta=*gabi::at<cXyz>(0x350);')
        }
    } | Set-Content "$out/game-server.inc" -Encoding utf8
    [regex]::Match($link, '(?ms)^BOOL daPy_lk_c::checkSuccessGuard\(.*?^\}').Value.Replace('daPy_lk_c::','Shield::') |
        Set-Content "$out/guard.inc" -Encoding utf8
    & {
        foreach ($method in 'Set','ClrAtHitInf','ClrTgHitInf','ChkNoHitAtTg','SetAtTgCommonHitInf','ChkAtTg') {
            $body = [regex]::Matches($server, "(?ms)^(?:u32|void) cCcSState::$method\([^;{]*\) \{.*?^\}")
            if ($body.Count -ne 1) { throw "Cannot isolate collision method $method" }
            $body[0].Value
        }
    } | Set-Content "$out/server.inc" -Encoding utf8
    # The source glue normally maps these data declarations to guest addresses.
    $actor = $actor -replace '(?s)(static St(?:SphereSource|PartModelIndices|CollisionJoints) \w+) = \{.*?;', '$1;'
    $actor = $actor.Replace('static HIO_c l_HIO;', 'static auto& l_HIO = *gabi::at<HIO_c>(0x38000);')
    $actor = $actor.Replace('static StCollisionJoints cc_j_no;', 'static auto& cc_j_no = *gabi::at<StCollisionJoints>(0x38100);')
    # Controlled rig tests continue through morph calculation and cc_set.
    $actor = $actor.Replace('    if (!lastHit) damage_check(i_this);', '    if (!lastHit) damage_check(i_this); if (!fullPose) return 1;')
    $actor = $actor.Replace('    cc_set(i_this);', '    cc_set(i_this); return 1;')
    $actor | Set-Content "$out/actor.inc" -Encoding utf8
    $flags = @('-std=c++20','-O2','-ffp-contract=off','-funsigned-char','-DGABI_GAME_BUILD=1',
        '-DGABI_T60=1','-Wno-invalid-offsetof','-ffunction-sections','-Wl,--gc-sections',
        "-I$out",'-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    & $Compiler @flags -static tests/hybrid_stalfos.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Stalfos fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Stalfos checks failed' }
    $controls = [ordered]@{
        'stale-origin' = 'sweepStart'
        'double-damage' = 'damage =='
        'short-protection' = 'damage==expected'
        'lost-projectile' = 'mHitObj==arrow'
        'repeat-guard' = 'blocks==unsigned'
        'frozen-joint' = 'mCenter.x==240'
        'old-eye' = 'blocks==unsigned'
        'count-stop' = 'damage==expected'
        'mutated-cut' = 'mBreakHealth==10'
        'replaced-spl' = 'reaction==-1'
    }
    foreach ($control in $controls.Keys) {
        $expected = $controls[$control]
        $result = & "./$out/check.exe" $control 2>&1
        if ($LASTEXITCODE -ne 1 -or "$result" -notmatch $expected) {
            throw "Stalfos control $control was not detected"
        }
        Write-Output "Rejected $control"
    }
    $global:LASTEXITCODE = 0
} finally { Pop-Location }
