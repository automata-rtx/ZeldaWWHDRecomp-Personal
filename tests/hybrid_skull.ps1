param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/skull-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src=Get-Content -Raw decomp/wwhd_src/d/actor/d_a_bl.cpp
    function Read-SkullPart($pattern) {
        $matchesFound=[regex]::Matches($src,"(?ms)$pattern")
        if ($matchesFound.Count -ne 1) {throw "Cannot isolate skull movement $pattern"}
        $matchesFound[0].Value
    }
    & {
        Read-SkullPart '^static void blSkullHalf\(.*?^\}'
        Read-SkullPart '^BOOL daBL_Execute\(.*?(?=^    t60w::Guard)'
        '    if (!split) return FALSE; t60_set_dt(1.f);'
        Read-SkullPart '^    bl_mDoMtx_YrotS\(reinterpret_cast<u8\*>\(matrixStack\(\)\), \(s16\)a->current.angle.y\);\s+gabi::Local<cXyz> forward, direction;\s+forward->x = 0;\s+forward->y = 0;\s+forward->z = a->speedF;.*?^    BG_check\(a\);'
        '    t60_set_dt(.5f); return TRUE; }'
    } | Set-Content "$out/skull.inc"
    & $Compiler -std=c++20 -static -O2 -UNDEBUG -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_skull.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) {throw 'Skull fixture compile failed'}
    & "./$out/check.exe"
    if ($LASTEXITCODE) {throw "Skull motion failed $LASTEXITCODE"}
} finally {Pop-Location}
