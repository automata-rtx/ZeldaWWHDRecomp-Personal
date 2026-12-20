# Offline branch harness. No generated game data or executable needed.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-link-terrain-16'
    New-Item -ItemType Directory -Force $out | Out-Null
    function Export-LinkCode([string]$unit, [string]$pattern) {
        $source = Get-Content "decomp/wwhd_src/d/actor/d_a_player_main_$unit.cpp" -Raw
        $found = [regex]::Matches($source, "(?ms)$pattern")
        if ($found.Count -ne 1) { throw "Cannot isolate Link code in $unit for $pattern" }
        $found[0].Value
    }
    & {
        foreach ($name in 'changeSwimProc','setWaterY','autoGroundHit','changeAutoJumpProc') {
            Export-LinkCode '03' "^(?:BOOL|void) daPy_lk_c::$name\(\) \{.*?^\}"
        }
        foreach ($name in 'changeSwimUpProc','procSmallJump') {
            Export-LinkCode '05' "^BOOL daPy_lk_c::$name\(\) \{.*?^\}"
        }
        # The normal decomp glue places these be<float> locals on the guest stack.
        (Export-LinkCode '05' '^BOOL daPy_lk_c::procLargeDamage\(\) \{.*?^\}') -replace 'cXyz (start|end);', 'gabi::Local<cXyz> local_$1; auto& $1 = *local_$1.get();'
        Export-LinkCode '04b' '^BOOL daPy_lk_c::changeFrontWallTypeProc\(\) \{.*?^\}'
        Export-LinkCode '07' '^BOOL daPy_lk_c::changeSwimOutProc\(\) \{.*?^\}'
        Export-LinkCode '06' '^BOOL daPy_lk_c::checkNotCrawlStand\(cXyz\* param_0\) \{.*?^\}'
        Export-LinkCode '06' '^BOOL daPy_lk_c::procHangClimb_init\(f32 param_0\) \{.*?^\}'
        Export-LinkCode '06' '^static bool saveClimbContact\(.*?^\}'
        Export-LinkCode '06' '^void daPy_lk_c::checkBgClimbMove\(\) \{.*?^\}'
        'void LinkFixture::advance() { const float dt = t60::dt(); assert(dt == .5f);'
        Export-LinkCode '03' '^    f32 oldY = speed.y;\s+f32 sy;.*?^        current.pos.z = q\[2\];'
        '    } mOldSpeed.copy(speed); }'
        'void LinkFixture::changes(bool liveTerrain) {'
        Export-LinkCode '04' '^        const bool lkT60ChgHeld = .*?(?=^        changeDamageProc\(\);)'
        '}'
        'bool LinkFixture::landingReady(bool liveTerrain) {'
        Export-LinkCode '04' '^    const bool freshLanding = .*?;'
        'return freshLanding; }'
        'void LinkFixture::afterBody(bool liveTerrain) {'
        Export-LinkCode '04' '^    if \(liveTerrain && mCurProc != .*?;'
        '}'
        'void LinkFixture::observe(u32 acf, float moveStartY) {'
        Export-LinkCode '04' '^    setWaterY\(\);\s+const bool lkT60SnapOn.*?(?=^    // FORK: final support)'
        '}'
    } | Set-Content "$out/terrain.inc" -Encoding UTF8
    & {
        Export-LinkCode '06' '^f32 daPy_lk_c::getCrawlMoveSpeed\(\) \{.*?^\}'
        Export-LinkCode '06' '^BOOL daPy_lk_c::procCrawlAutoMove\(\) \{.*?^\}'
    } | Set-Content "$out/crawl.inc" -Encoding UTF8
    & $Compiler -static -std=c++20 -O2 -UNDEBUG -ffp-contract=off -Wall -Wextra -Werror -DHYBRID_LINK_BRANCHES "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_link_contacts.cpp -o "$out/branches.exe"
    if ($LASTEXITCODE) { throw 'Link contact compilation failed' }
    & "./$out/branches.exe"
    if ($LASTEXITCODE) { throw 'Link contact tests failed' }
} finally {
    Pop-Location
}
