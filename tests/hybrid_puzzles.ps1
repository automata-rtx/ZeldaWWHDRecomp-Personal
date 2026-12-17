# Offline only. Compile the actor functions against synthetic engine services.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-puzzles'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    function Export-PuzzleFunctions([string]$actor, [string[]]$names) {
        $file = "decomp/wwhd_src/d/actor/d_a_$actor.cpp"
        $source = Get-Content $file -Raw
        foreach ($name in $names) {
            $pattern = "(?m)^(?:static )?\w+ $name\([^\r\n;]*\) \{(?:[^\r\n]*\}|[\s\S]*?^\})"
            $found = [regex]::Matches($source, $pattern)
            if ($found.Count -ne 1) { throw "Cannot isolate $name in $file" }
            $found[0].Value
        }
    }
    & {
        Export-PuzzleFunctions player_main_08 'daPy_lk_c::getTactMusic'
        Export-PuzzleFunctions swtact 'daSwTact_c::getAnswer','daSwTact_c::_execute'
        Export-PuzzleFunctions swattack 'daSwAt_c::_execute'
        Export-PuzzleFunctions swhit0 'daSwhit0_c::checkHit','daSwhit0_c::actionOffWait','daSwhit0_c::actionOnWait',
            'daSwhit0_c::actionOnTimer','daSwhit0_c::actionToOnReady','daSwhit0_c::actionToOnOrder',
            'daSwhit0_c::actionToOnDemo','daSwhit0_c::DemoProc','daSwhit0_Execute'
        'namespace TagEvent {'
        Export-PuzzleFunctions tag_event 'order','selectMjEvent','huntRange'
        '}'
        Export-PuzzleFunctions tag_event 'daTag_Event_c::huntBlocked','daTag_Event_c::actionHunt',
            'daTag_Event_c::actionSpeHunt','daTag_Event_c::actionMjHunt','daTag_Event_c::actionReady',
            'daTag_Event_c::actionHunt2','daTag_Event_Execute'
    } | Set-Content "$out/puzzles.inc" -Encoding UTF8
    & $Compiler -static -std=c++20 -ffp-contract=off -Wall -Wextra -Werror "-I$out" -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_puzzles.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Puzzle compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Puzzle checks failed' }
} finally {
    Pop-Location
}
