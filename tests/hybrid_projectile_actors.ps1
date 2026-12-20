# Offline. Compile actor decisions against synthetic surfaces and hit flags.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-projectile-actors-$PID"
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    function Export-ProjectileActor([string]$file, [string[]]$names) {
        $source = Get-Content "decomp/wwhd_src/$file" -Raw
        foreach ($name in $names) {
            $matchesFound = [regex]::Matches($source, "(?m)^static (?:inline )?\w+ $name\([^\r\n;]*\) \{(?:[^\r\n]*\}|[\s\S]*?^\})")
            if ($matchesFound.Count -ne 1) { throw "Cannot isolate $name" }
            $matchesFound[0].Value
        }
    }
    & {
        Export-ProjectileActor 'd/actor/d_a_esa.cpp' 'bg_check','daEsa_Execute'
        Export-ProjectileActor 'include/d/actor/d_a_oq_t60.h' 'oq_t60_delete','oq_t60_delete_pending','oq_t60_delete_due','oq_t60_cc_set'
        Export-ProjectileActor 'd/actor/d_a_oq_exec.cpp' 'BG_check_','tama_delete','tama_break','action_tama_shoot'
        # Isolate the actual gravity, clamp, move and arc correction together.
        $oq = Get-Content 'decomp/wwhd_src/d/actor/d_a_oq_exec.cpp' -Raw
        $move = [regex]::Matches($oq, '(?ms)^    const f32 t60Vy0 = a_this->speed.y;.*?(?=^    BG_check_\(i_this\);)')
        if ($move.Count -ne 1) { throw 'Cannot isolate Octorok shot movement' }
        'static void shotMove(oq_class* i_this) {'
        '    auto* a_this = i_this; const int t = i_this->mType; cXyz out{};'
        $move[0].Value
        '}'
        Export-ProjectileActor 'd/actor/d_a_fallrock.cpp' 'daFallRock_Execute'
    } | Set-Content "$out/actors.inc" -Encoding UTF8
    & $Compiler -static -std=c++20 -ffp-contract=off -Wall -Wextra -Werror "-I$out" `
        -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_projectile_actors.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Actor compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Actor tests failed' }
} finally {
    Pop-Location
}
