# Offline. Syntax-check the actor units and run movement and command paths on analytic terrain.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    $out = "build/hybrid_companions-$PID"
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src = 'decomp/wwhd_src'
    $md = "$src/d/actor/d_a_npc_md_exec.cpp"
    $cb = "$src/d/actor/d_a_npc_cb1_exec.cpp"
    $flags = @('-std=c++20', '-ffp-contract=off', '-DGABI_GAME_BUILD=1',
               '-isystem', "$src/include", '-isystem', 'decomp/tools/verify/include',
               '-isystem', 'runtime/include')
    # Guest data binding normally maps this global to be<s16> at 101D5F38.
    $main = Get-Content "$src/d/actor/d_a_npc_md.cpp" -Raw
    $main.Replace('static s16 m_flyingTimer;', 'static be<s16> m_flyingTimer;') | Set-Content "$out/md.cpp" -Encoding utf8
    & $Compiler @flags -fsyntax-only $md $cb "$out/md.cpp" "$src/d/actor/d_a_npc_md_event.cpp" "$src/d/actor/d_a_npc_cb1_act.cpp"
    if ($LASTEXITCODE) { throw 'Companion syntax check failed' }
    function Get-CompanionCode($file, $first, $end) {
        $code = Get-Content -LiteralPath $file -Raw
        $i = $code.IndexOf($first)
        if ($i -lt 0) { throw "Cannot find $first in $file" }
        $j = $code.IndexOf($end, $i)
        if ($i -lt 0 -or $j -le $i) { throw "Cannot isolate $first in $file" }
        $code.Substring($i, $j - $i)
    }
    & {
        Get-CompanionCode "$src/include/d/t60_whole.h" 'namespace t60w {' '/* angle carried in a float'
        'template<class A> static inline void t60pic_record(A*, const Ops<A>&, const float*) {} }'
        'namespace t60nh {'
        Get-CompanionCode "$src/include/d/t60_npc_held.h" 'template <class A> struct Logic' 'enum { kJoints'
        '}'
    } | Set-Content "$out/guard.inc" -Encoding utf8
    & {
        'using gabi::fmuls_ppc; using gabi::fadds_ppc; using gabi::fsubs_ppc;'
        '#define T60_SMOOTH(...) assert(t60::dt()==1.f)'
        Get-CompanionCode "$src/SSystem/SComponent/c_lib.cpp" 'f32 cLib_addCalc(be<f32>* pValue' '/* 0200ED84 */'
        '#undef T60_SMOOTH'
        '#define player_addCalc cLib_addCalc'
        'void Actor::objWindHitCheck(Wind* cylinder) {'
        Get-CompanionCode "$src/d/actor/d_a_player.cpp" '    gabi::Local<cXyz> target, radial, difference, scaled, radialScaled;' '/* 023D4A54 */'
        '#undef player_addCalc'
        Get-CompanionCode $md 'static inline bool md_pmf_is' '/* play-object button'
        Get-CompanionCode $md 'BOOL daNpc_Md_c::returnLinkCheck()' '/* 02287754 */'
        Get-CompanionCode "$src/d/actor/d_a_npc_md.cpp" 'static inline f32 md_stickValue(' 'static inline void md_setPlayerAction'
        Get-CompanionCode "$src/d/actor/d_a_npc_cb1_act.cpp" 'static inline f64 cb1_stickValue(' '/* mDoAud_monsSeStart'
        Get-CompanionCode $cb 'static inline BOOL cb1_pmfIs' 'static inline void cb1_pmfSet'
        Get-CompanionCode $cb 'static inline void cb1_landAt' '/* 0221FDF0 */'
        Get-CompanionCode $md 'namespace hybridCompanion {' '#endif'
        Get-CompanionCode $md 'static inline void md_stepDown' '/* 02288B08 */'
        Get-CompanionCode $cb 'static inline void cb1_freeMove' '/* 0222091C */'
        'BOOL Actor::executeMid() { if(md) {'
        Get-CompanionCode $md '        md_freeMove(this);' '        if (fork60::beam::split()'
        '        return TRUE; }'
        Get-CompanionCode $cb '        cb1_freeMove(this);' '    }'
        '        } return TRUE; }'
        'void Actor::mdClose() {'
        Get-CompanionCode $md '        auto* step = hybridCompanion::take' '        setBitStatus(daMdStts_UNK20000);'
        Get-CompanionCode $md '        if (!mAcch.ChkGroundHit()) {' '        if (mAcch.GetGroundH() == -1000000000.0f ||'
        '}'
        'void Actor::cbClose() {'
        Get-CompanionCode $cb '        auto* step = hybridCompanion::take' '        cb1_m_status() ='
        '}'
        'void Actor::propeller() {'
        Get-CompanionCode "$src/d/actor/d_a_npc_cb1_act.cpp" '        dComIfGp_setAStatus(6);' '    }'
        '}'
        'void Actor::flyAction(BOOL param_1,float force,short yaw,BOOL param_4) {'
        '    drift=force; driftYaw=yaw; bool isMakarPlayer = controlled == this; float temp3 = mPropellerSpeed * .0002f;'
        Get-CompanionCode $cb '    const bool touched = isMakarPlayer' '        cb1_flyAir(this,'
        '        expiries += calcFlyingTimer(); gravity = 0; }'
        '    if (mActionStatus == 2) {'
        Get-CompanionCode $cb '        if (cb1_m_flyingTimer() != 0 && param_1)' '        if (mFlyHeight > hio.mFlyDriftHeight)'
        Get-CompanionCode $cb '        if (param_4 || (!isMakarPlayer' '        } else if (mAcch.ChkGroundHit() && mAnmTblIdx == 6)'
        '        }'
        '    } else if (mActionStatus >= 3) {'
        Get-CompanionCode $cb '        if (mAcch.ChkGroundHit() || (touched' '            } else if (mAnmTblIdx != 4)'
        '            } } }'
        '}'
        Get-CompanionCode $cb 'BOOL daNpc_Cb1_c::calcFlyingTimer()' '// HD: (unnamed;'
        Get-CompanionCode $cb 'BOOL daNpc_Cb1_c::flyCheck()' '/* 022222AC */'
        Get-CompanionCode "$src/d/actor/d_a_npc_cb1_act.cpp" 'BOOL daNpc_Cb1_c::hitPlayerAction' '/* 0222555C */'
        'void Actor::mdImpact(bool damage) { if(damage) {'
        $mainAction = "$src/d/actor/d_a_npc_md.cpp"
        $hit = Get-CompanionCode $mainAction 'BOOL daNpc_Md_c::hitPlayerAction' '/* 02293FA8 */'
        $jump = Get-CompanionCode $mainAction 'BOOL daNpc_Md_c::jumpPlayerAction' '/* 02294160 */'
        foreach ($action in @($hit,$jump)) {
            $i = $action.IndexOf('if (mActionStatus == ACTION_ONGOING_1)')
            $j = $action.IndexOf('} else if (mAnmEnd != 0)', $i)
            $action.Substring($i, $j-$i+1)
            if ($action -eq $hit) { '} else {' }
        }
        '} }'
        'void Actor::makarReturn() {'
        Get-CompanionCode $cb '                const auto* cmd = hybridCompanion::input(this);' '                playerAction(nullptr);'
        '}'
        'BOOL Actor::mdFlap() {'
        Get-CompanionCode "$src/d/actor/d_a_npc_md.cpp" '        if (hybridCompanion::pressed(this, md_trigA(0))) {' '        if (mActionStatus == ACTION_ONGOING_1)'
        'if (mActionStatus == 2) { auto* flyingTimer = &timer;'
        Get-CompanionCode $mainAction '            md_calcTimer(flyingTimer);' '            if (mAnmPrmIdx != 0x2e'
        Get-CompanionCode "$src/d/actor/d_a_npc_md.cpp" '            if (!(current.pos.y < mBasePosY))' '        if (!checkStatus(daMdStts_UNK2)) {'
        'return TRUE; }'
    } | Set-Content "$out/actors.inc" -Encoding utf8
    & $Compiler @flags -static -Wall -Wextra -Werror "-I$out" tests/hybrid_companions.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Companion fixture compilation failed' }
    & "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Companion checks failed' }
} finally {
    Pop-Location
}
