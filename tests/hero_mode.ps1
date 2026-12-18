# Offline only. Exercise the fork with the game's original HD accessors.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hero-mode-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src='decomp/wwhd_src'
    $methods=Get-Content "$src/d/hd_save_slot_flags.cpp" -Raw
    $body=[regex]::Matches($methods,'(?ms)^BOOL hdSaveSlotFlags_c::isLoaded\(\).*?^void hdSaveSlotFlags_c::copyFrom\(.*?^\}')
    if ($body.Count -ne 1) { throw 'Cannot isolate the game difficulty methods' }
    $body[0].Value | Set-Content "$out/flags.inc" -Encoding utf8
    $source=Get-Content runtime/src/mods/player_name.cpp -Raw
    $regions=@('(?ms)^const uint32_t kSaveInfoPtr = .*?^constexpr uint32_t kCardInfo = [^;]+;',
               '(?ms)^uint32_t save_info\(\).*?^int slot\(.*?^\}',
               '(?ms)^void service\(Cpu\* c\) \{.*?(?=^    test_rename\(\);)')
    $glue = foreach ($pattern in $regions) {
        $match=[regex]::Matches($source,$pattern)
        if ($match.Count -ne 1) { throw "Cannot isolate the game-thread handoff at $pattern" }
        $match[0].Value
    }
    @($glue,'}') | Set-Content "$out/handoff.inc" -Encoding utf8
    & $Compiler -std=c++20 -O2 -static -UNDEBUG -DGABI_GAME_BUILD=1 "-I$out" -Iruntime/src -Iruntime/include -isystem "$src/include" -isystem decomp/tools/verify/include tests/hero_mode.cpp -o "$out/test.exe"
    if ($LASTEXITCODE) { throw 'Hero Mode test compilation failed' }
    & "./$out/test.exe"
    if ($LASTEXITCODE) { throw 'Hero Mode test failed' }
} finally { Pop-Location }
