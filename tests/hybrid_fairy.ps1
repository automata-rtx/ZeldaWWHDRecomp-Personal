# Offline only. Build the fairy, attention, collision, event and swing excerpts together.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-fairy'
    $src = 'decomp/wwhd_src/d'
    New-Item -ItemType Directory -Force $out | Out-Null
    function Export-FairyFunctions([string]$file, [string[]]$names) {
        $source = Get-Content "$src/$file.cpp" -Raw
        foreach ($name in $names) {
            $pattern = "(?ms)^(?:static )?\w+ $name\([^;{}]*?\) \{.*?^\}"
            $found = [regex]::Matches($source, $pattern)
            if ($found.Count -ne 1) { throw "Cannot isolate $name in $file" }
            $found[0].Value
        }
    }
    & {
        Export-FairyFunctions '../SSystem/SComponent/c_m3d' 'cM3d_Cross_CylCylDepth'
        Export-FairyFunctions d_attention 'dAttCatch_c_init','dAttCatch_c_request','dAttCatch_c_proc'
        Export-FairyFunctions d_event 'EventControl::catchCheck'
        Export-FairyFunctions d_item 'item_func_recover_faily'
        Export-FairyFunctions d_cc_d 'CollisionHD::dCcD_GObjInf::ChkCoHit'
        Export-FairyFunctions actor/d_a_player_main_07 'daPy_lk_c::procBottleSwing'
        Export-FairyFunctions actor/d_a_npc_fa1 'fa1_calcTimerU16','Fa1_acceptedCatch','Fa1_checkCollision','daNpc_Fa1_c::_execute',
            'daNpc_Fa1_c::position_move','daNpc_Fa1_c::normal_move','daNpc_Fa1_c::checkBinCatch',
            'daNpc_Fa1_c::init_get_player_move','daNpc_Fa1_c::get_player_move',
            'daNpc_Fa1_c::init_escape_move','daNpc_Fa1_c::escape_move'
    } | Set-Content "$out/fairy.inc" -Encoding utf8
    & $Compiler -std=c++20 -DGABI_GAME_BUILD=1 -DGABI_T60=1 -ffp-contract=off -isystem decomp/wwhd_src/include `
        -isystem decomp/tools/verify/include -isystem runtime/include -fsyntax-only "$src/actor/d_a_npc_fa1.cpp"
    if ($LASTEXITCODE) { throw 'Fairy production syntax check failed' }
    & $Compiler -static -std=c++20 -ffp-contract=off -Wall -Wextra -Werror "-I$out" tests/hybrid_fairy.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Fairy fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Fairy fixture failed' }
} finally {
    Pop-Location
}
