# Extract the shared enemy motion code. The fixture supplies an analytical floor.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-knockback-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src = Get-Content decomp/wwhd_src/c/c_damagereaction.cpp -Raw
    function Export-KnockbackBlock($pattern) {
        $matchesFound = [regex]::Matches($src, "(?ms)$pattern")
        if ($matchesFound.Count -ne 1) { throw "Cannot isolate $pattern" }
        $matchesFound[0].Value
    }
    & {
        'namespace {'
        Export-KnockbackBlock '^struct T60drSpeedMove \{.*?^static void t60dr_fall_left\(.*?^\}'
    } | Set-Content "$out/flight.inc" -Encoding utf8
    Export-KnockbackBlock '^    const bool freshLaunch = [^;]+;' | Set-Content "$out/start.inc" -Encoding utf8
    Export-KnockbackBlock '^    bool first = t60::dt\(\) == 1.0f \|\| t60::first_step\(\), count = .*?dr->mDownTimers\[i\]--;' |
        Set-Content "$out/count.inc" -Encoding utf8
    $wall = Export-KnockbackBlock '^    if \(dr->mKnockbackSpeed != 0.0f && react == 0 && dr->mAcch.ChkWallHit\(\)\).*?^        dr->mKnockbackSpeed = 0.0f;'
    $wall.Replace('dr->mAcch.ChkWallHit()', 'touch') | Set-Content "$out/wall.inc" -Encoding utf8
    Export-KnockbackBlock '^        if \(dr->mDownTimers\[0\] == 0\) \{' | Set-Content "$out/allow.inc" -Encoding utf8
    Export-KnockbackBlock '^        \} else if \(dr->mDownTimers\[0\] == 1 .*?^        \}' | Set-Content "$out/pitch.inc" -Encoding utf8
    $condition = Export-KnockbackBlock '^    if \(dr->mAcch.ChkGroundHit\(\) && \(freshLaunch .*?\) \{'
    $condition.Replace('dr->mAcch.ChkGroundHit()', 'hit') | Set-Content "$out/impact.inc" -Encoding utf8
    Export-KnockbackBlock '^            f32 dt = t60::dt\(\);\s+f32 quarter = 0.25f;.*?(?=^            // HD: disabled modes)' |
        Set-Content "$out/move.inc" -Encoding utf8
    Export-KnockbackBlock '^            if \(t60Pos != nullptr\).*?^            \}' |
        Set-Content "$out/end.inc" -Encoding utf8
    & $Compiler -std=c++20 -O2 -UNDEBUG -ffp-contract=off -static -DGABI_GAME_BUILD=1 -DGABI_T60=1 "-I$out" -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include -isystem runtime/include tests/hybrid_knockback.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Knockback compile failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Knockback checks failed' }
} finally { Pop-Location }
