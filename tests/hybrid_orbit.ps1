# Offline draw fixture. Compile the working tree's camera path without linking a guest.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
$out = Join-Path $PSScriptRoot "hybrid_orbit_$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path $out | Out-Null
try {
    $src = Join-Path $PSScriptRoot '../runtime/src'
    $draw = Get-Content -LiteralPath "$src/t60/t60_draw.cpp" -Raw
    & {
        foreach ($region in @(
            '^struct Exec \{.*?^std::unordered_map<uint32_t, Exec> g_exec;',
            '^struct CamStep \{.*?^std::unordered_map<uint32_t, CamHist> g_cams;',
            '^constexpr float kRotStick\b.*?^void rot_from_newest\(.*?^\}',
            '^bool same_cam\(.*?^\}',
            '^bool camera\(.*?^\}'
        )) {
            $found = [regex]::Matches($draw, "(?ms)$region")
            if ($found.Count -ne 1) { throw "Cannot isolate $region from t60_draw.cpp" }
            $found[0].Value
        }
    } | Set-Content -LiteralPath "$out/camera.inc" -Encoding utf8
    & $Compiler -std=c++20 -static -Wall -Wextra -Werror -ffp-contract=off -DWWHD_DECOMP=1 "-I$src" "-I$out" "$PSScriptRoot/hybrid_orbit.cpp" -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Camera fixture compilation failed' }
    & "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Camera draw checks failed' }
} finally {
    foreach ($path in "$out/check.exe", "$out/camera.inc", $out) {
        if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path }
    }
}
