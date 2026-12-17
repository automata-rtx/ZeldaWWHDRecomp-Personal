# Offline flower packet with synthetic guest memory and controlled engine services.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hybrid-plants-$PID"
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src='decomp/wwhd_src'
    $flower=Get-Content "$src/d/d_flower.cpp" -Raw
    & {
        foreach ($name in 'dFlower_data_c::WorkCo','dFlower_data_c::WorkAt_NoCutAnim',
                 'dFlower_data_c::WorkAt','flower60_addCalcAngleS','flower60_chaseAngleS',
                 'flower60_recover_between','dFlower_data_c::hitCheck','dFlower_packet_c::calc',
                 'dFlower_packet_c::newAnm','dFlower_packet_c::update',
                 'dFlower_room_c::newData','dFlower_packet_c::setData') {
            $found=[regex]::Matches($flower,"(?ms)^(?:static )?(?:void|s32) $name\([^;{]*\) \{.*?^\}")
            if ($found.Count -ne 1) { throw "Cannot isolate $name" }
            $found[0].Value
        }
    } | Set-Content "$out/flower.inc" -Encoding utf8
    $flags=@('-std=c++20','-ffp-contract=off','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-Wno-invalid-offsetof',
             '-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    # Only autoglue supplies these guest table initializers.
    $tree=Get-Content "$src/d/d_tree.cpp" -Raw
    $wood=Get-Content "$src/d/d_wood.cpp" -Raw
    ($tree -replace '(?m)^(static TreeVertexCounts l_vertexCounts\[4\]) = .*;','$1;') | Set-Content "$out/tree.cpp"
    ($wood -replace '(?ms)^(static (?:WoodModeProcEntry mode_proc|dWood::AttrSway_c L_attr_kSways)\[.*?\]) = \{.*?^\};','$1;') | Set-Content "$out/wood.cpp"
    & $Compiler @flags -fsyntax-only "$src/d/d_flower.cpp" "$out/tree.cpp" "$out/wood.cpp"
    if ($LASTEXITCODE) { throw 'Plant syntax check failed' }
    & $Compiler @flags -Wall -Wextra -Werror -Wno-unused-parameter -static "-I$out" tests/hybrid_plants.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Flower compilation failed' }
    & "./$out/check.exe"
    $flowerResult = $LASTEXITCODE
    function Export-PlantFunctions($Source,$Names) {
        foreach ($name in $Names) {
            $matchesFound=[regex]::Matches($Source,"(?ms)^(?:static )?(?:void|s32|bool) $name\([^;{]*\) \{.*?^\}")
            if ($matchesFound.Count -ne 1) { throw "Cannot isolate $name" }
            $matchesFound[0].Value
        }
    }
    & {
        [regex]::Match($tree,'(?ms)^static const f32 groundRaise .*?^static const f32 windFrequency .*?;').Value
        Export-PlantFunctions $tree @('tree_ensureAnm','tree60_animate_between','dTree_data_c::WorkCo','dTree_data_c::WorkAt',
            'dTree_data_c::hitCheck','dTree_data_c::animation','TreePacketState::newAnm','TreePacketState::calc')
    } | ForEach-Object {
        # Mirror the glue's placement of BE locals in the guest window.
        $_ -replace '(?m)^( +)(cXyz|TreeMassHitInfo) (\w+);','$1Local<$2> tmp_$3; auto& $3=*tmp_$3;'
    } | Set-Content "$out/tree.inc"
    & {
        [regex]::Match($wood,'(?ms)^static f32 woodZero .*?^static f32 woodWindStrong .*?;').Value
        [regex]::Match($wood,'(?ms)^namespace WoodUnitConstants .*?^using namespace WoodUnitConstants;').Value
        Export-PlantFunctions $wood @('zeroPhases','dWood::Packet_c::search_anm','hdWood_searchAnimation',
            'dWood::Anm_c::mode_cut_init','dWood::Anm_c::mode_cut','checkAnimation','woodClaim','pushHit',
            'dWood::Unit_c::cc_hit_before_cut','dWood::Unit_c::proc','dWood::Packet_c::calc_cc',
            'wood60_play_between','woodPlayCut','dWood::Packet_c::calc')
    } | Set-Content "$out/wood.inc"
    foreach ($type in 'TREE','WOOD') {
        & $Compiler @flags -Wall -Wextra -Werror -Wno-unused-parameter -static "-I$out" "-D$type" -x c++ tests/hybrid_plants.h -o "$out/$type.exe"
        if ($LASTEXITCODE) { throw "$type compilation failed" }
        & "./$out/$type.exe"
        if ($LASTEXITCODE) { throw "$type checks failed $LASTEXITCODE" }
    }
    if ($flowerResult) { throw "Flower checks failed $flowerResult" }
} finally { Pop-Location }
