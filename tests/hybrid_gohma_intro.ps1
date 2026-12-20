# Offline Gohma intro decision. No stage or game resources.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $src='decomp/wwhd_src'
    $out="build/hybrid-gohma-intro-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $boss=Get-Content -Raw "$src/d/actor/d_a_btd.cpp"
    function Read-IntroSection($unit,$start,$end) {
        $i=$unit.IndexOf($start)
        if ($i -lt 0) { throw "Missing $start" }
        $j=$unit.IndexOf($end,$i)
        if ($j -lt 0) { throw "Missing $end" }
        $unit.Substring($i,$j-$i)
    }
    @(
        Read-IntroSection $boss 'static inline bool gohmaShutterPending(' '    if (mode == 1) {'
        '}'
        Read-IntroSection $boss 'void btdExecCameraResume(' '/* inlined into move'
        'void selectIntro(btd_class* i_this) { u32 save=0, flags=0; s32 completed; f32 random;'
        Read-IntroSection $boss '    completed = btdGuest_dSv_memBit_c_isDungeonItem(save + 0x798, 5);' '    u32 game = play();'
        '}'
    ) | Set-Content "$out/intro.inc"
    & $Compiler -std=c++20 -Wno-invalid-offsetof -O2 -static -UNDEBUG -DGABI_GAME_BUILD=1 -DGABI_T60=1 "-I$out" -Iruntime/include -isystem "$src/include" -isystem decomp/tools/verify/include tests/hybrid_gohma_intro.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Gohma intro fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Gohma intro handoff failed' }
} finally { Pop-Location }
