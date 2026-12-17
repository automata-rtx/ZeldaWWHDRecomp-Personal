# Offline guest-free flight tests. Compile the actual procedures and check
# the complete translation units against the real game headers as well.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hybrid-projectile-flight-$PID"
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src='decomp/wwhd_src'
    function Export-FlightProcedures([string]$file,[string[]]$names) {
        $source=Get-Content "$src/d/actor/d_a_$file.cpp" -Raw
        foreach ($name in $names) {
            $found=[regex]::Matches($source,"(?ms)^(?:static inline )?\w+ $name\([^\r\n;]*\) \{[^\r\n]*\r?\n.*?^\}")
            if ($found.Count -ne 1) { throw "Cannot isolate $name" }
            $found[0].Value
        }
    }
    & {
        Export-FlightProcedures 'arrow' 'at_cps_set','proc_is','rebound','daArrow_c::_atHit','daArrow_c::check_water_in','daArrow_c::procMove','daArrow_c::procReturn','daArrow_c::procWater','daArrow_c::procStop_Actor'
        Export-FlightProcedures 'boomerang' 'daBoomerang_c::resetLockActor','daBoomerang_c::checkBgHit','daBoomerang_c::procMove'
    } | Set-Content "$out/flight.inc" -Encoding utf8
    # Keep the actual procedure latch and dispatch between the light and
    # attention updates. Only the guest function pointer call is simulated.
    $execute=Export-FlightProcedures 'arrow' 'daArrow_c::_execute'
    $dispatch=[regex]::Matches($execute,'(?ms)^    setLightEffect\(\);(.*?)^    u32 cx =')
    if ($dispatch.Count -ne 1) { throw 'Cannot isolate arrow procedure dispatch' }
    $dispatch[0].Groups[1].Value | Set-Content "$out/dispatch.inc" -Encoding utf8
    Export-FlightProcedures 'swattack' 'daSwAt_c::_execute' | Set-Content "$out/switch.inc" -Encoding utf8
    $flags=@('-std=c++20','-ffp-contract=off','-DGABI_GAME_BUILD=1','-DGABI_T60=1',
             '-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    # Probe the host-side caches separately. The unglued actor translation
    # units also declare guest-owned tables with big-endian fields.
    foreach ($actor in 'arrow','boomerang','boko') {
        "#include `"d/actor/d_a_$actor.h`"`n#include `"d/actor/d_a_${actor}_hybrid.h`"" |
            & $Compiler @flags -DGABI_HOST_BE_PROBE=1 -x c++ -fsyntax-only -
        if ($LASTEXITCODE) { throw "Guest field in $actor host storage" }
    }
    $server="$src/SSystem/SComponent/c_cc_s.cpp"
    & $Compiler @flags -fsyntax-only "$src/d/actor/d_a_arrow.cpp" "$src/d/actor/d_a_boomerang.cpp" "$src/d/actor/d_a_oq_exec.cpp" $server
    if ($LASTEXITCODE) { throw 'Projectile syntax check failed' }
    & $Compiler @flags -Wall -Wextra -Werror -static "-I$out" tests/hybrid_projectile_flight.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Flight compilation failed' }
    $PSNativeCommandUseErrorActionPreference=$false
    & "./$out/check.exe"
    $flightExit=$LASTEXITCODE
    $source=Get-Content $server -Raw
    & {
        foreach ($name in 'Set','ClrAtHitInf','ClrTgHitInf','ChkNoHitAtTg','SetAtTgCommonHitInf','ChkAtTg') {
            $found=[regex]::Matches($source,"(?ms)^(?:u32|void) cCcSState::$name\([^;{]*\) \{.*?^\}")
            if ($found.Count -ne 1) { throw "Cannot isolate collision method $name" }
            $found[0].Value
        }
    } | Set-Content "$out/server.inc" -Encoding utf8
    & $Compiler @flags -O2 -static "-I$out" tests/hybrid_projectile_server.cpp -o "$out/server.exe"
    if ($LASTEXITCODE) { throw 'Projectile server compilation failed' }
    & "./$out/server.exe"
    $serverExit=$LASTEXITCODE
    if ($flightExit -or $serverExit) { throw "Projectile checks failed (flight=$flightExit, server=$serverExit)" }
} finally { Pop-Location }
