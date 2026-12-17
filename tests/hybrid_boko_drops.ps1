# Offline actor branch harness. Engine services and terrain are synthetic.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-boko-drops-$PID"
    New-Item -ItemType Directory -Force -Path $out | Out-Null
    $item = Get-Content decomp/wwhd_src/d/actor/d_a_item.cpp -Raw
    $boko = Get-Content decomp/wwhd_src/d/actor/d_a_boko.cpp -Raw
    function Export-DropFunctions($src, [string[]]$names) {
        foreach ($name in $names) {
            $functions = [regex]::Matches($src, "(?ms)^(?:static )?(?:BOOL|void) $name\([^;{]*\) \{.*?^\}")
            if ($functions.Count -ne 1) { throw "Cannot isolate $name" }
            $functions[0].Value
        }
    }
    & {
        [regex]::Matches($item, '(?ms)^enum \{.*?\};') | ForEach-Object { $_.Value }
    } | Set-Content "$out/items.inc" -Encoding utf8
    & {
        Export-DropFunctions $item 'daItem_c::_daItem_execute','daItem_c::execWaitMain','daItem_c::mode_wait',
            'daItem_c::checkPlayerGet','daItem_c::checkGetItem','daItem_c::timeCount','daItem_c::itemGetExecute',
            'daItem_c::mode_proc_call','daItem_c::checkItemDisappear',
            'itemGetCallBack','daItem_c::itemActionForRupee','daItem_c::itemActionForHeart',
            'daItem_c::itemActionForKey','daItem_c::itemActionForEmono','daItem_c::itemActionForArrow'
        Export-DropFunctions $boko 'daBoko_c::execute','daBoko_c::procCarry','daBoko_c::procThrow','daBoko_c::setThrowReverse',
            'daBoko_c::procMove','daBoko_c::procMove_init','daBoko_c::procWait_init'
    } | Set-Content "$out/actors.inc" -Encoding utf8
    # The guest member-function table needs generated glue. Check everything else.
    ($item -replace '(?ms)^static ItemModeEntry l_modeProc\[\] = \{.*?^\};','static ItemModeEntry l_modeProc[3];') |
        Set-Content "$out/item.cpp" -Encoding utf8
    $flags = @('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-ffp-contract=off',
               '-isystem','decomp/wwhd_src/include','-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    & $Compiler @flags -fsyntax-only "$out/item.cpp"
    if ($LASTEXITCODE) { throw 'Item syntax check failed' }
    & $Compiler -std=c++20 -static -ffp-contract=off -Wall -Wextra -Wno-unused-parameter -Werror "-I$out" `
        -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_boko_drops.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Actor checks failed' }

    $server = Get-Content decomp/wwhd_src/SSystem/SComponent/c_cc_s.cpp -Raw
    & {
        foreach ($method in 'Set','ClrAtHitInf','ClrTgHitInf','ChkNoHitAtTg','SetAtTgCommonHitInf','ChkAtTg') {
            $body = [regex]::Matches($server, "(?ms)^(?:u32|void) cCcSState::$method\([^;{]*\) \{.*?^\}")
            if ($body.Count -ne 1) { throw "Cannot isolate collision method $method" }
            $body[0].Value
        }
    } | Set-Content "$out/server.inc" -Encoding utf8
    & $Compiler @flags -static -O2 -UNDEBUG "-I$out" -x c++ tests/hybrid_boko_drops.h -o "$out/server.exe"
    if ($LASTEXITCODE) { throw 'Pickup server compilation failed' }
    & "./$out/server.exe"
    if ($LASTEXITCODE) { throw 'Pickup server checks failed' }
} finally {
    Pop-Location
}
