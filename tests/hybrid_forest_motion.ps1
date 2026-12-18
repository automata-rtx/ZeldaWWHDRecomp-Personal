# Offline. No game, image, or guest resources required.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid_forest_motion'
    $src = 'decomp/wwhd_src'
    New-Item -ItemType Directory -Force $out | Out-Null
    $units = @{}
    foreach ($name in 'btd','btd_damage','bita','kui','dr2','bmd','bmd_exec','bmd_move','bmdhand','bmdfoot') {
        $unit = (Get-Content -Raw "$src/d/actor/d_a_$name.cpp").Replace([string][char]13,'')
        $units[$name] = $unit
        # Declarations for guest constants normally rewritten by autoglue.
        $unit = $unit -replace '(?s)static const Mtx34 mtx_adj = .*?;', 'extern const Mtx34 mtx_adj;'
        $unit = $unit -replace 'static cXyz g_pos\(0.0f, 0.0f, 0.0f\);','extern cXyz g_pos;'
        $unit = $unit -replace 'static const s32 ((jab|punch)_bck)\[\] = .*?;', 'static const be<s32> $1[10]{};'
        Set-Content "$out/$name.cpp" $unit
    }
    $include = @('-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    $files = $units.Keys | ForEach-Object { "$out/$_.cpp" }
    foreach ($rate in 0,1) {
        & $Compiler -std=c++20 -Wno-invalid-offsetof -DGABI_GAME_BUILD=1 "-DGABI_T60=$rate" @include -fsyntax-only @files
        if ($LASTEXITCODE) { throw "forest actor syntax, GABI_T60=$rate" }
    }
    function Read-ForestSection($name,$start,$end) {
        $unit = $units[$name]
        $i = $unit.IndexOf($start)
        if ($i -lt 0) { throw "Missing $start" }
        $j = $unit.IndexOf($end,$i)
        if ($j -lt 0) { throw "Missing $end" }
        $unit.Substring($i,$j-$i)
    }
    @(
        Read-ForestSection btd 'struct SprayStep :' 'void btdExecCamera('
        Read-ForestSection bmd_exec 'static fork60::forest::Protection coreProtection' '/* inlined into core_move'
        'bool landing(bmd_class* i_this) { auto* actor=i_this;'
        Read-ForestSection bmd_move '    const bool landed = fork60::mode()' '    if (landed || actor->current.pos.y'
        '    return bounce; }'
        Read-ForestSection bmd_exec 'struct FlowerMotion :' 'static FlowerMotion flowerMotion'
        Read-ForestSection bmd_exec 'static void flowerShapes(' '// Motion anchors'
        Read-ForestSection bmd_exec 'static BOOL daBmd_Execute(' '    auto physical = fork60::forest::Decision{};'
        '    ++decisions; return TRUE; }'
        Read-ForestSection btd 'struct GohmaPose :' '    static Mtx34* nozzle('
        '    static Mtx34* nozzle(unsigned) { return &mouthMatrix; }'
        Read-ForestSection btd '    void start(btd_class* a)' '    auto decision = fork60::forest::Decision{};'
        '    ++decisions; return TRUE; }'
        Read-ForestSection bmdfoot 'static void footHalf(' 'static inline void attack_1('
        Read-ForestSection bmdfoot 'static BOOL daBmdfoot_Execute(' '    auto decision = fork60::forest::Decision{};'
        '    ++decisions; return TRUE; }'
        Read-ForestSection bmdhand 'static inline void handHalf(' 'static inline void hand_move('
        Read-ForestSection bmdhand 'static BOOL daBmdhand_Execute(' '    auto decision = fork60::forest::Decision{};'
        '    ++decisions; return TRUE; }'
    ) | Set-Content "$out/motion.inc"
    foreach ($header in 'true60','d/t60_whole') {
        $file = "$out/$header.h"
        New-Item -Force -ItemType File $file | Out-Null
    }
    & $Compiler -std=c++20 -ffp-contract=off -Wall -Werror -static -DGABI_T60=1 -DGABI_GAME_BUILD=1 "-I$out" "-I$src/include" tests/hybrid_forest_motion.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'forest fixture compilation' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'forest physics regression' }
} finally { Pop-Location }
