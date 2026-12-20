# Offline grass packet and collision tests, with no game assets or installation.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hybrid-vegetation-$PID"
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src='decomp/wwhd_src'
    # The displacement server uses the derived collision view. The pickup
    # server normally sees the base view of the same +0x10 attack word.
    (Get-Content "$src/include/d/fork_pickup_server.h" -Raw).Replace('->mObjAt.mType','->mAtType') |
        Set-Content "$out/pickup.inc"
    $grass=Get-Content "$src/d/d_grass.cpp" -Raw
    & {
        foreach ($name in 'dGrass_data_c::WorkAt','dGrass_data_c::hitCheck','dGrass_packet_c::calc','dGrass_packet_c::newAnm',
                 'dGrass_room_c::newData','dGrass_packet_c::setData','dGrass_packet_c::update') {
            $found=[regex]::Matches($grass,"(?ms)^(?:void|s32) GrassHD::$name\([^;{]*\) \{.*?^\}")
            if ($found.Count -ne 1) { throw "Cannot isolate $name" }
            $found[0].Value
        }
    } | Set-Content "$out/grass.inc" -Encoding utf8
    $mass=Get-Content "$src/d/d_cc_mass_s.cpp" -Raw
    $check=[regex]::Matches($mass,'(?ms)^u32 dCcMassS_MngNative::Chk\([^;{]*\) \{.*?^\}')
    if ($check.Count -ne 1) { throw 'Cannot isolate mass query' }
    $check[0].Value | Set-Content "$out/mass.inc" -Encoding utf8
    # Omit the glue-initialized guest member-function table in the syntax check.
    $item=Get-Content "$src/d/actor/d_a_item.cpp" -Raw
    ($item -replace '(?ms)^static ItemModeEntry l_modeProc\[\] = \{.*?^\};','static ItemModeEntry l_modeProc[3];') | Set-Content "$out/item.cpp"
    $flags=@('-std=c++20','-ffp-contract=off','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-Wno-invalid-offsetof',
             '-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    & $Compiler @flags -fsyntax-only "$out/item.cpp" "$src/d/d_grass.cpp" "$src/d/d_cc_mass_s.cpp" "$src/d/d_s_play_8.cpp"
    if ($LASTEXITCODE) { throw 'Syntax check failed' }
    & $Compiler @flags -Wall -Wextra -Werror -static "-I$out" tests/hybrid_vegetation.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Vegetation compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Vegetation checks failed' }
} finally { Pop-Location }
