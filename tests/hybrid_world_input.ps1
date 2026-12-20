# Offline, no game image. Compile the actual button/selection and wind paths.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-world-input'
    New-Item -ItemType Directory -Force $out | Out-Null
    function Export-WorldInput([string]$file,[string[]]$names) {
        $src = Get-Content "decomp/wwhd_src/$file.cpp" -Raw
        foreach ($name in $names) {
            $result = [regex]::Matches($src,"(?m)^(?:static )?(?:inline )?\w+ $name\([^\r\n;]*\) \{[\s\S]*?^\}")
            if ($result.Count -ne 1) {throw "Failed to isolate $file $name"}
            $result[0].Value
        }
    }
    & {
        Export-WorldInput d/d_attention_2 @('dAttention_c_judgementButton','dAttention_c_judgementTriggerProc','dAttention_c_judgementLostCheck','dAttention_c_judgementStatusSw','dAttention_c_judgementStatusHd')
        Export-WorldInput d/d_attention_3 @('forkLockCursor')
        $src = Get-Content decomp/wwhd_src/d/d_attention_3.cpp -Raw
        $src.Substring($src.IndexOf('struct ForkLockTurn'),$src.IndexOf('static inline void copy_pos')-$src.IndexOf('struct ForkLockTurn'))
        $lib = Get-Content decomp/wwhd_src/SSystem/SComponent/c_lib.cpp -Raw
        $lib.Substring($lib.IndexOf('#define T60_SMOOTH('),$lib.IndexOf('#define T60_SMOOTH2(')-$lib.IndexOf('#define T60_SMOOTH('))
        Export-WorldInput SSystem/SComponent/c_lib @('cLib_addCalc')
        $wind = Get-Content decomp/wwhd_src/d/d_kankyo_wether.cpp -Raw
        $wind.Substring($wind.IndexOf('struct ForkWindSegment'),$wind.IndexOf('/* 0257D398 */')-$wind.IndexOf('struct ForkWindSegment'))
    } | Set-Content "$out/calls.inc" -Encoding UTF8
    & $Compiler -std=c++20 -static -O2 -ffp-contract=off -UNDEBUG "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_world_input.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) {throw 'Failed compiling lock/wind'}
    & "$out/check.exe"
    if ($LASTEXITCODE) {throw 'Lock/wind check failed'}
} finally { Pop-Location }
