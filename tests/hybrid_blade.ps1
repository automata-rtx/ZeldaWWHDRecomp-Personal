# Exercise Link's actual registration branch together with the server filter.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-blade-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src = Get-Content decomp/wwhd_src/d/actor/d_a_player_main_04.cpp -Raw
    $block = [regex]::Matches($src, '(?ms)^        const bool blade = fork60::blade::active.*?^        \}\s*(?=^    \} else \{\s*daPy_swBlur_)')
    if ($block.Count -ne 1) { throw 'Cannot isolate blade submission' }
    Set-Content "$out/submit.inc" $block[0].Value
    $server = Get-Content decomp/wwhd_src/SSystem/SComponent/c_cc_s.cpp -Raw
    & {
        '#include "hybrid_orca.h"'
        foreach ($method in 'Set','ClrAtHitInf','ClrTgHitInf','ChkNoHitAtTg','SetAtTgCommonHitInf','ChkAtTg','Move') {
            $body = [regex]::Matches($server, "(?ms)^(?:u32|void) cCcSState::$method\([^;{]*\) \{.*?^\}")
            if ($body.Count -ne 1) { throw "Cannot isolate collision method $method" }
            $body[0].Value
        }
    } | Set-Content "$out/server.inc"
    function Export-LessonPath($unit,$pattern) {
        if ($unit -ne 'd_cc_d') { $unit = "actor/d_a_$unit" }
        $text = Get-Content "decomp/wwhd_src/d/$unit.cpp" -Raw
        $match = [regex]::Matches($text,"(?ms)$pattern")
        if ($match.Count -ne 1) { throw "Cannot isolate $pattern in $unit" }
        $match[0].Value
    }
    & {
        (Export-LessonPath d_cc_d '^u32 CollisionHD::dCcD_GObjInf::ChkTgHit\(\).*?^\}') -replace 'CollisionHD::dCcD_GObjInf::','GuardHit::'
        Export-LessonPath player_main_08 '^static inline void lk_cutAt\(.*?^\}'
        'static BOOL lk_procCutCommon(daPy_lk_c* p,J3DFrameCtrl* fc,u8,u8,float,float,float,float start,float end,float,u16) { lk_cutAt(p,fc,start,end); return TRUE; }'
        Export-LessonPath player_main_08 '^BOOL daPy_lk_c::procCutF\(\).*?^\}'
        Export-LessonPath player_main_04 '^void daPy_lk_c::setSwordAtCollision\(\).*?^\}'
        'void daPy_lk_c::setCollision() { int proc;'
        Export-LessonPath player_main_04 '^    lkT60_atFrameEntry\(.*?;'
        Export-LessonPath player_main_04 '^    u32 rflg = mResetFlg0;\s+if \(rflg & LinkCollisionConstants::daPyRFlg0_UNK2\).*?/\* daPyFlg0_CUT_AT_FLG \*/'
        '        }'
        # Omit particles and blur. Keep the inactive reset path.
        Export-LessonPath player_main_04 '^        const bool blade = fork60::blade::active.*?^    \} else \{\s*(?=daPy_swBlur_)'
        Export-LessonPath player_main_04 '^        if \(mCurProc == LinkCollisionConstants::daPyProc_BOTTLE_OPEN_e.*?offNoResetFlg0\(daPyFlg0_CUT_AT_FLG\).*?\*/'
        '    } }'
        Export-LessonPath npc_ji1_teachsp '^enum \{\s+CUT_TYPE_NONE = .*?^\};'
        Export-LessonPath npc_ji1_teachsp '^static inline void OnTgShield.*?^static inline void OffTgShield[^\r\n]+'
        Export-LessonPath npc_ji1_teachsp '^BOOL daNpc_Ji1_c::checkCutType\(.*?^\}'
        Export-LessonPath npc_ji1 '^void daJi1_TgHitCallback\(.*?^\}'
        'BOOL daNpc_Ji1_c::teachAction(void*) { auto* player=reinterpret_cast<Ji1PlayerHD*>(hero);'
        Export-LessonPath npc_ji1_teach '^        if \(checkCutType\(player->getCutType\(\), mTeachStep\)\).*?(?=^            if \(mAnimation == 0xA && checkCutType)'
        '        } return TRUE; }'
        Export-LessonPath npc_ji1_exec '^BOOL daNpc_Ji1_c::_execute\(\).*?(?=^  dComIfGp_get\(\);)'
        '  ++polls; pollDt=t60::dt(); teachAction(nullptr);'
        Export-LessonPath npc_ji1_exec '^  mGuardCyl.SetC\(.*?^\}'
    } | Set-Content "$out/lesson.inc"
    & {
        # In-flight update, hit reader, rally, cooldown and real registrations.
        # No stage, emitters, AI or boss-side swing in the fixture.
        Export-LessonPath fganon '^static void energy_ball_move\(.*?(?=^    if \(actor->mBallState == 35\))'
        '    if (actor->mBallState == 35) { actor->mBallState=0; return; }'
        Export-LessonPath fganon '^    if \(actor->mBallState >= 3\) \{.*?(?=^        fg_PSMTXTrans)'
        '        bool sword=false, bottle=false, reflected=false;'
        (Export-LessonPath fganon '^        if \(actor->mBallState == 4\) \{\s+// The actual incoming.*?^        \}') -replace '(?s)gabi::call_ptr<s32>.*?player\);','bottleSwing;'
        Export-LessonPath fganon '^        const bool targetHit = fg_dCcD_GObjInf_ChkTgHit.*?(?=^        if \(splitBall \? spent)'
        '    } }'
        Export-LessonPath fganon '^BOOL daFganon_Execute\(.*?^\}'
    } | Set-Content "$out/rally.inc"
    & $Compiler -std=c++20 -static -O2 -UNDEBUG -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 "-I$out" -Itests -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_blade.cpp tests/hybrid_orca.cpp tests/hybrid_rally.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Blade compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Blade checks failed' }
    Write-Output 'PASS Hybrid blade vectors, collision dispatch, Orca lessons and Phantom Ganon rallies'
} finally { Pop-Location }
