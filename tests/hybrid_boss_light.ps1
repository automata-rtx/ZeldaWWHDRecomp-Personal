# Offline only. Real collision dispatch helpers and encounter readers, synthetic guest memory.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid_boss_light-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    function Export-EncounterBlock($actor,$pattern) {
        $src = Get-Content "decomp/wwhd_src/d/actor/d_a_$actor.cpp" -Raw
        $blocks = [regex]::Matches($src,"(?ms)$pattern")
        if ($blocks.Count -ne 1) { throw "Cannot isolate $actor $pattern" }
        $blocks[0].Value
    }
    & {
        Export-EncounterBlock pw '^s32 Big_pow_down_check\(pw_class\* actor\) \{.*?^\}'
        Export-EncounterBlock bpw '^BOOL body_atari_check\(bpw_class \*i_this\) \{.*?(?=^    if \(s16\(at<bpw_class>\(a\)->mActionState\) != 0x53\))'
        '    return FALSE; }'
        Export-EncounterBlock bpw '^static void bpwSolid\(.*?^static bool bpwLightTurn\(.*?^\}'
        'void updateLight(bpw_class* i_this) { unsigned a = ea(i_this); switch (s16(i_this->mActionState)) {'
        Export-EncounterBlock bpw '^    case 0x50: \{\s+search_get_skull\(i_this, 2\);.*?(?=^    case 0x52:)'
        '    } }'
        'void timers(bpw_class* i_this) { unsigned a=ea(i_this); bool physical=true;'
        Export-EncounterBlock bpw '^    for \(u32 i = 0; i < 10; i\+\+\) \{\s+// bpwLightTurn owns.*?^    \}'
        '}'
    } | Set-Content "$out/readers.inc"
    & {
        'static void updateStrings(att_class* i_this, bgn_att_view_c* boss, bool cylinder, bool sphere, bool active) {'
        '    const bool hybrid=fork60::mode()==1 && t60::steps()==2;'
        (Export-EncounterBlock att '^    int r30 = i_this->mStringNo;.*?(?=^    i_this->current.pos.copy)') -replace 'i_this->mCyl.ChkTgHit\(\)','cylinder' -replace 'i_this->mSph.ChkTgHit\(\)','sphere'
        '    bgn_att_view_c* b=boss; i_this->attention_info.flags=active;'
        Export-EncounterBlock att '^    if \(hybrid\) \{\s+wwhd_t60_latch_set\(key,.*?^    \}'
        '}'
    } | Set-Content "$out/strings.inc"
    $geo = Get-Content decomp/wwhd_src/SSystem/SComponent/c_m3d.cpp -Raw
    & {
        foreach ($name in 'cM3d_Len3dSqPntAndSegLine','cM3d_Cross_CpsSph') {
            $fn = [regex]::Matches($geo,"(?ms)^s32 $name\(.*?^\}")
            if ($fn.Count -ne 1) { throw "Cannot isolate $name" }
            $fn[0].Value
        }
    } | Set-Content "$out/geometry.inc"
    & $Compiler -std=c++20 -static -O2 -UNDEBUG -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 "-I$out" -Itests -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_boss_light.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Boss light compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw "Boss light checks failed $LASTEXITCODE" }
} finally { Pop-Location }
