# Offline. Exercise the actor lighting calls and the runtime's actual save/restore list.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid_enemy_flash-$PID"
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src = 'decomp/wwhd_src'
    function Export-FlashRegion($file, $begin, $end = '^\}') {
        $body = Get-Content $file -Raw
        $region = [regex]::Matches($body, "(?ms)$begin.*?$end")
        if ($region.Count -ne 1) { throw "Cannot isolate $begin in $file" }
        '#line {0} "{1}"' -f $body.Substring(0, $region[0].Index).Split([char]10).Length,$file
        $region[0].Value
    }
    & {
        'namespace interp {'
        Export-FlashRegion runtime/src/interp.cpp '^static bool hybrid_on\('
        Export-FlashRegion runtime/src/interp.cpp '^struct TevKeep ' '^void interp_tevstr_keep\(.*?^\}'
        Export-FlashRegion runtime/src/test_aids.cpp '^extern "C" void hook_025626A4\('
        Export-FlashRegion "$src/d/d_kankyo_6.cpp" '^static inline void copyTevWorkColors\('
        Export-FlashRegion "$src/include/d/actor/d_a_bk_t60.h" '^static inline bool bk_t60_first\(' '\}'
        foreach ($enemy in 'bk','mo2','ki','pt') {
            $arg = switch ($enemy) { 'mo2' { 'actor' } 'ki' { 'a_this' } default { 'i_this' } }
            $suffix = switch ($enemy) { 'pt' { '' } 'ki' { '_execute' } default { '_exec' } }
            "void $($enemy)Light(fopAc_ac_c* $arg) {"
            Export-FlashRegion "$src/d/actor/d_a_$enemy$suffix.cpp" '^    if \((bk_t60_first|t60c::first)\(\)\)\s+settingTevStruct\(' ';'
            '}'
        }
        'void lightArrowFog(fopAc_ac_c* ac) { const float zero = 0;'
        Export-FlashRegion "$src/c/c_damagereaction.cpp" '^            ac->tevStr.mFogColor.b =' 'ac->tevStr.mFogEndZ = [^;]+;'
        '}'
    } | Set-Content "$out/flash.inc" -Encoding UTF8
    & $Compiler -std=c++20 -static -Wall -Wextra -Werror -O2 -DWWHD_DECOMP=1 -DGABI_GAME_BUILD=1 "-I$out" -Iruntime/src -isystem runtime/include -isystem "$src/include" -isystem decomp/tools/verify/include tests/hybrid_enemy_flash.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Enemy lighting fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Enemy lighting checks failed' }
} finally {
    Pop-Location
}
