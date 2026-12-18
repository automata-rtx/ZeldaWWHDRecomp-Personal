# Offline. Exercise the production movement and mesh checks without a game image.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    $out = "build/hybrid_npc_walk-$PID"
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    function Get-NpcWalkCode([string]$file, [string]$first, [string]$end) {
        $text = Get-Content -LiteralPath "decomp/wwhd_src/$file" -Raw
        $i = $text.IndexOf($first)
        $j = $text.IndexOf($end, $i)
        if ($i -lt 0 -or $j -le $i) { throw "Missing NPC test dependency in $file" }
        $text.Substring($i, $j - $i)
    }
    & {
        Get-NpcWalkCode 'SSystem/SComponent/c_bg_s.cpp' '/* 02008254 */' '/* 020082C0 */'
        Get-NpcWalkCode 'd/d_bg_s.cpp' '/* 024EEABC */' '/* 024EEB2C */'
        Get-NpcWalkCode 'f_op/f_op_actor_mng_2.cpp' 'struct T60ArcRecord' '/* 025D6894 */' |
            ForEach-Object { "namespace {`n$_" }
        Get-NpcWalkCode 'SSystem/SComponent/c_lib.cpp' '#define T60_SMOOTH2(' 'using Float ='
        Get-NpcWalkCode 'SSystem/SComponent/c_lib.cpp' '/* 0200ED84 */' '/* 0200EDC8 */'
        Get-NpcWalkCode 'SSystem/SComponent/c_lib.cpp' '/* 0200F5C8 */' '/* 0200F62C */'
    } | Set-Content "$out/npc_walk.inc" -Encoding utf8
    # Compile the actor branches themselves with synthetic route and animation services.
    & {
        foreach ($name in 'gp1','ob1','kf1','pf1','ko1_b','bm1_b','btsw2','photo_exec','mn_exec','bmcon1','people_exec') {
            $file = "d/actor/d_a_npc_$name.cpp"
            "void ${name}Mid() {"
            Get-NpcWalkCode $file '        if (hybridNpc::midpoint()' '        return '
            '}'
        }
        'void kfClose(const hybridNpc::Walk* walk) {'
        Get-NpcWalkCode 'd/actor/d_a_npc_kf1.cpp' '        hybridNpc::move(this' '        play_animation();'
        '}'
        'void koClose() { auto& fields = *this;'
        Get-NpcWalkCode 'd/actor/d_a_npc_ko1_b.cpp' '        const auto* walk = hybridNpc::pending' '    }'
        '}'
        'void ko_clcMovSpd() { auto& fields = *this; s16 value = 0; s16* angle = &value;'
        Get-NpcWalkCode 'd/actor/d_a_npc_ko1_b.cpp' '    switch (fields.mStatus)' '    cLib_chaseAngleS'
        '    current.angle.y = *angle; chase(); }'
        'void pathMove() { speedF = 2;'
        Get-NpcWalkCode 'd/actor/d_a_npc_btsw2.cpp' '    if (hybridNpc::previewActor' '    gabi::Local<cXyz> remaining;'
        '    ++arrivals; }'
        Get-NpcWalkCode 'd/actor/d_a_npc_mn_exec.cpp' 'void daNpcMn_c::executeWalk()' '/* 0229F2B0 */' |
            ForEach-Object { $_.Replace('daNpcMn_c::','') }
        'void mnClose() { auto* walk = hybridNpc::decide(this); executeWalk();'
        Get-NpcWalkCode 'd/actor/d_a_npc_mn_exec.cpp' '    if (mBckIdx == BCK_WALK)' '    gabi::Local<cXyz> center;'
        '}'
    } | Set-Content "$out/npc_branches.inc" -Encoding utf8
    foreach ($name in 'kk1_b','yw1','p2_exec','tc') {
        $file = "d/actor/d_a_npc_$name.cpp"
        & {
            'void mid() {'
            Get-NpcWalkCode $file '        if (hybridNpc::midpoint()' '        return TRUE;'
            '}'
            if ($name -eq 'kk1_b') {
                Get-NpcWalkCode 'd/actor/d_a_npc_kk1_c.cpp' 'BOOL daNpc_Kk1_c::walk_1()' '/* 022703B4 */' |
                    ForEach-Object { $_.Replace('daNpc_Kk1_c::','') }
            } elseif ($name -eq 'yw1') {
                Get-NpcWalkCode $file 'BOOL daNpc_Yw1_c::walk_1()' '/* 022FF190 */' |
                    ForEach-Object { $_.Replace('daNpc_Yw1_c::','') }
            } elseif ($name -eq 'p2_exec') {
                Get-NpcWalkCode 'd/actor/d_a_npc_p2_act.cpp' 'void daNpc_P2_c::goal_goalpos_to_talkpos()' 'void daNpc_P2_c::goal_goalpos_wait()' |
                    ForEach-Object { $_.Replace('daNpc_P2_c::','') }
            } else {
                Get-NpcWalkCode $file 'void daNpc_Tc_c::statusWalkToJail()' '/* 022EC5C4 */' |
                    ForEach-Object { $_.Replace('daNpc_Tc_c::','') }
                'void close() {'
                Get-NpcWalkCode $file '    const auto* walk = hybridNpc::decide(this);' '    if (mType == TYPE_WHITE'
                '    statusWalkToJail(); cLib_chaseF(&speedF, mTargetSpeed, 0.1f); lookBack();'
                Get-NpcWalkCode $file '    if (mStatus != STATUS_WALK_TO_STOOL)' '    tevStr.mRoomNo ='
                '}'
            }
        } | Set-Content "$out/$name.inc" -Encoding utf8
    }
    # Check guest types without the member pointer tables lowered by the game build.
    & {
        $file = 'd/actor/d_a_npc_mn_exec.cpp'
        Get-NpcWalkCode $file '#include' 'static MnExecuteInit'
        Get-NpcWalkCode $file 'bool daNpcMn_c::_execute()' '    const auto* walk = hybridNpc::decide(this);'
        '    return true; }'
    } | Set-Content "$out/manny.cpp" -Encoding utf8
    & $Compiler -std=c++20 -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 `
        -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include -isystem runtime/include `
        -fsyntax-only "$out/manny.cpp"
    if ($LASTEXITCODE) { throw 'Manny syntax check failed' }
    & $Compiler -std=c++20 -static -Wall -Wextra -Werror -ffp-contract=off "-I$out" `
        -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include `
        tests/hybrid_npc_walk.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'NPC walk compilation failed' }
    & "$out/check.exe"
    if ($LASTEXITCODE) { throw 'NPC walk checks failed' }
} finally {
    Pop-Location
}
