# Offline only. Compile the actor paths against controlled collision services.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $src = 'decomp/wwhd_src'
    $out = 'build/hybrid_boss_flower'
    New-Item -ItemType Directory -Force $out | Out-Null
    Set-Content "$out/true60.h" ''
    function Export-BossFunction([string]$unit, [string]$name) {
        $text = (Get-Content -Raw "$src/d/actor/d_a_$unit.cpp").Replace("`r",'')
        $start = $text.IndexOf($name)
        if ($start -lt 0) { throw "Missing $name in $unit" }
        $end = $text.IndexOf("`n}",$start)
        if ($end -lt 0) { throw "Unterminated $name in $unit" }
        $text.Substring($start,$end+2-$start)
    }
    $exec = (Get-Content -Raw "$src/d/actor/d_a_bmd_exec.cpp").Replace("`r",'')
    function Read-FlowerSection([string]$from, [string]$to) {
        $i = $exec.IndexOf($from)
        if ($i -lt 0) { throw "Missing $from" }
        $j = $exec.IndexOf($to,$i)
        if ($j -lt 0) { throw "Missing $to" }
        $exec.Substring($i,$j-$i)
    }
    $forest = (Get-Content -Raw "$src/include/d/actor/d_a_bmd_btd_hybrid.h").Replace("`r",'')
    $start = $forest.IndexOf('struct Protection {')
    $end = $forest.IndexOf("`n};",$start)
    @(
        'namespace fork60::forest {'
        $forest.Substring($start,$end+3-$start)
        '}'
        Export-BossFunction bmd 'static void ride_call_back('
        Export-BossFunction bmd_exec 'static inline void flowerBackground('
        Export-BossFunction bmd_exec 'static inline s16 flowerHalf('
        Export-BossFunction bmd_exec 'static void flowerBgTimer('
        Read-FlowerSection 'static void flowerPhysical(' '    coreProtection.count('
        '    const auto flowerMotion = restingTilt(a);'
        Read-FlowerSection '    const bool stopped = closing' '    mDoMtx_XrotM(mDoMtx_stack_c::get(), a->shape_angle.x);'
        Read-FlowerSection '    s16 angle = a->mPetalAngle;' '    fork60::forest::pose(a->mpBodyMorf'
        '}'
        'void finishFlower(bmd_class* i_this, bool split=true) { struct {bool split;} physical{split};'
        Read-FlowerSection '    flowerBgTimer(i_this,' '    if (i_this->mVineCutTimer'
        Read-FlowerSection '    fork60::flower::stroke.stop(' '    move(i_this);'
        '}'
        Export-BossFunction bst 'static void beam_move('
        Export-BossFunction bdk_obj 'void kankyo_cont('
    ) | Set-Content "$out/boss.inc"
    $move = (Get-Content -Raw "$src/d/actor/d_a_bmd_move.cpp").Replace("`r",'')
    $start = $move.IndexOf('    case 3:', $move.IndexOf('static inline void damage('))
    $end = $move.IndexOf('    case 5:', $start)
    $move.Substring($start,$end-$start) | Set-Content "$out/closing.inc"
    $hand = (Get-Content -Raw "$src/d/actor/d_a_bmdhand.cpp").Replace("`r",'')
    $start = $hand.IndexOf('            if ((i_this->mHandStep > 0)')
    $end = $hand.IndexOf('            break;', $start)
    $hand.Substring($start,$end-$start) | Set-Content "$out/cut.inc"
    & $Compiler -static -std=c++20 -ffp-contract=off -Wall -Werror -DGABI_T60=1 -DGABI_GAME_BUILD=1 "-I$out" "-I$src/include" tests/hybrid_boss_flower.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Boss fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Boss contact regression' }
} finally { Pop-Location }
