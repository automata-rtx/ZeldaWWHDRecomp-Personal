# Isolated collision and Link damage paths over synthetic guest memory.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-trap-damage-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src = 'decomp/wwhd_src'
    $actors = "$src/d/actor"
    $link = Get-Content "$actors/d_a_player_main_03.cpp" -Raw
    $registration = Get-Content "$actors/d_a_player_main_04.cpp" -Raw
    $server = Get-Content "$src/SSystem/SComponent/c_cc_s.cpp" -Raw
    $game = Get-Content "$src/d/d_cc_s.cpp" -Raw
    function Get-TrapRegion([string]$text, [string]$pattern) {
        $found = [regex]::Matches($text, "(?ms)$pattern")
        if ($found.Count -ne 1) { throw "Cannot isolate production region $pattern" }
        $found[0].Value
    }
    # Check the unmodified method against the actual Link class separately
    # from the executable harness and its host service adapters.
    & {
        '#include "d/actor/d_a_player_main_03.h"'
        '#include "d/fork_trap_contact.h"'
        Get-TrapRegion $link '^static inline void linkCopyPositionWords\(.*?^\}'
        Get-TrapRegion $link '^cXyz\* daPy_lk_c::getDamageVec\(.*?^\}'
    } | Set-Content "$out/player.cpp" -Encoding utf8
    & {
        foreach ($method in 'Set','ClrAtHitInf','ClrTgHitInf','ChkNoHitAtTg','SetAtTgCommonHitInf','ChkAtTg') {
            Get-TrapRegion $server "^(?:u32|void) cCcSState::$method\([^;{]*\) \{.*?^\}"
        }
    } | Set-Content "$out/server.inc" -Encoding utf8
    & {
        foreach ($method in 'ChkShieldFrontRange','ChkShield','CalcTgPlusDmg','SetAtTgGObjInf','ChkAtTgHitAfterCross') {
            $methodBody = Get-TrapRegion $game "^(?:u32|void|bool) dCcS::$method\([^;{]*\) \{.*?^\}"
            $methodBody.Replace('dCcS::','').Replace('dCcD_GStts::Stts_NoActor_e','noActor').Replace('cXyz delta;', 'auto& delta=*gabi::at<cXyz>(0x350);').Replace('stackArgsHD()->tgSttsAsGSttsHD()', 'args.tgGStts')
        }
    } | Set-Content "$out/game-server.inc" -Encoding utf8
    & {
        Get-TrapRegion (Get-Content "$src/SSystem/SComponent/c_m3d.cpp" -Raw) '^s32 cM3d_Cross_CylCylPosition\(.*?^\}'
        (Get-TrapRegion (Get-Content "$actors/d_a_obj_trap.cpp" -Raw) '^void daObjTrap_c::set_co_pos\(.*?^\}').Replace('gabi::Local<cXyz> p;', 'auto* p = gabi::at<cXyz>(0x360);').Replace('p.get()', 'p')
        Get-TrapRegion (Get-Content "$actors/d_a_obj_trap.cpp" -Raw) '^static void trapGeometry\(.*?^\}'
    } | Set-Content "$out/cylinder.inc" -Encoding utf8
    & {
        $object = Get-Content "$src/d/d_cc_d.cpp" -Raw
        foreach ($method in 'ChkTgHit','GetTgHitObj') {
            $reader = Get-TrapRegion $object "^u32 CollisionHD::dCcD_GObjInf::$method\(\) \{.*?^\}"
            $reader.Replace('CollisionHD::dCcD_GObjInf::', 'Receipt::').Replace('mGObjTg.GetAc()', 'findActor(mGObjTg.mApid)')
        }
        Get-TrapRegion $link '^struct DamageRecovery \{.*?^\};'
        (Get-TrapRegion (Get-Content "$actors/d_a_player_main.cpp" -Raw) '^BOOL daPy_lk_c::checkSuccessGuard\(.*?^\}').Replace('daPy_lk_c::','Receiver::')
        (Get-TrapRegion $link '^BOOL daPy_lk_c::setDamagePoint\(.*?^\}').Replace('daPy_lk_c::','Receiver::')
        # Provide scratch guest addresses for the three locals mapped by source glue.
        $vec = Get-TrapRegion $link '^cXyz\* daPy_lk_c::getDamageVec\(.*?^\}'
        $vec.Replace('daPy_lk_c::','Receiver::').Replace('cXyz xz;', 'auto& xz=*gabi::at<cXyz>(0x370);').Replace('cXyz d;', 'auto& d=*gabi::at<cXyz>(0x380);').Replace('cXyz v;', 'auto& v=*gabi::at<cXyz>(0x390);')
        'void Receiver::registerBody() { int proc=mCurProc;'
        (Get-TrapRegion $registration '^    if \(\(mModeFlg & LinkCollisionConstants::ModeFlg_DAMAGE\).*?^    LinkCollision_setCollider\(&mCyl\);').Replace('mCyl.ClrTgHit();','clearTarget(&mCyl);')
        '}'
        'int Receiver::receive() {'
        Get-TrapRegion $link '^    auto recovery = DamageRecovery.*?^    \}'
        # Ordinary dry-land contact, no forced action, terrain or electrical return.
        '    u32 damage;'
        Get-TrapRegion $link '^        damage = \(u8\)mStts.m_dmg;.*?(?=^    \}\s+u32 spl;)'
        Get-TrapRegion $link '^    u32 spl;.*?(?=^    if \(mModeFlg & 0x04000000\))'
        Get-TrapRegion $link '^        if \(LK_cylChkTgHit\(\) && mCurProc != 0x6D.*?^        \} else if \(isAttr\) \{' |
            ForEach-Object { $_.Substring(0,$_.LastIndexOf(' else if')) }
        'return 0; }'
        'int Receiver::procLargeDamage_init(int type,int,int,int) {'
        Get-TrapRegion $link '^    mDamageWaitTimer = mDemo\.mDemoMode .*?;'
        Get-TrapRegion $link '^        cXyz\* v = getDamageVec\(&mCyl\);\s+s16 a = cM_atan2s\(v->x, v->z\);\s+current.angle.y = a;'
        'return type; }'
    } | Set-Content "$out/link.inc" -Encoding utf8
    $flags = @('-std=c++20','-ffp-contract=off','-DGABI_GAME_BUILD=1','-DGABI_T60=1',
               '-Wno-invalid-offsetof','-isystem',"$src/include",'-isystem','decomp/tools/verify/include',
               '-isystem','runtime/include')
    & $Compiler @flags -fsyntax-only "$src/SSystem/SComponent/c_cc_s.cpp" "$out/player.cpp"
    if ($LASTEXITCODE) { throw 'Trap damage production syntax check failed' }
    & $Compiler @flags -O2 -static "-I$out" tests/hybrid_trap_damage.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Trap damage compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Trap damage checks failed' }
} finally { Pop-Location }
