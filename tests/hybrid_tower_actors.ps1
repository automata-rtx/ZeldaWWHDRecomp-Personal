# Offline. Exercise the Windows source rewrite without opening any game files.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
      [switch]$FixtureOnly,
      [string]$Python="$HOME/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe")
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hybrid_tower-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $root='decomp/wwhd_src'
    function Export-TowerCode([string]$unit, [string]$start, [string]$end="\n}") {
        $file="$root/d/actor/d_a_$unit.cpp"
        if ($unit -like '*.h') { $file="$root/include/d/actor/d_a_$unit" }
        $text=(Get-Content -Raw $file).Replace("`r",'')
        $a=$text.IndexOf($start)
        $b=$text.IndexOf($end.Replace('\n',"`n"),$a)
        if ($a -lt 0 -or $b -le $a) {throw "Cannot extract $unit $start"}
        if ($end -eq '\n}') {$b+=2}
        $text.Substring($a,$b-$a)
    }
    @(
        Export-TowerCode bdk_sub 'void pos_move('
        Export-TowerCode bdk_sub 'void ground_move('
        Export-TowerCode bdk_move 'struct BdkStroke' '// HD: two debug reports'
    ) | Set-Content "$out/flight.inc"
    $down=Export-TowerCode bdk_act 'void t_down(' '    switch (i_this->mState)'
    $down.Substring($down.IndexOf('{')+1) | Set-Content "$out/down.inc"
    Export-TowerCode bomb_t60.h 'struct Throw :' '/* an earlier step' | Set-Content "$out/throw.inc"
    Export-TowerCode bomb '  if (bomb_t60::incoming(this))' '  const bool second=bomb_t60' | Set-Content "$out/incoming.inc"
    Export-TowerCode bomb 'u32 daBomb_c::procWait()' | Set-Content "$out/wait.inc"
    Export-TowerCode bomb 'void daBomb_c::bound(' | Set-Content "$out/bound.inc"
    Export-TowerCode bst_move 'static bool bstCatchBomb(' | Set-Content "$out/catch.inc"
    Export-TowerCode bdk_exe 'struct BdkCrest :' 'static BdkCrest bdkCrest' | Set-Content "$out/crest.inc"
    Export-TowerCode bdk_exe 'enum class BdkOutcome' '/* col_set' | Set-Content "$out/bdkDamage.inc"
    Export-TowerCode bdk_exe 'static inline void col_set(' | Set-Content "$out/bdkCol.inc"
    Export-TowerCode bdk_exe 'struct BdkPose :' 'static void bdkBody(' | Set-Content "$out/bdkPose.inc"
    Export-TowerCode bdk_exe 'static BOOL daBdk_Execute(' '    s16 angle = 0;' | Set-Content "$out/bdkExecute.inc"
    Export-TowerCode bst 'static void damage_check(' | Set-Content "$out/bstDamage.inc"
    Export-TowerCode bst_move 'static void bstRecoil(' '/* 020EB4BC */' | Set-Content "$out/bstFirst.inc"
    @(
        Export-TowerCode bdk_exe 'struct MaskKick :' '/* kamen_break_move'
        Export-TowerCode bdk_eff 'struct FeatherKick :' '/* eff_hane_move'
    ) | Set-Content "$out/pieces.inc"
    Set-Content "$out/true60.h" ''
    & $Compiler -static -std=c++20 -ffp-contract=off -Wall -Werror -DGABI_T60=1 -DGABI_GAME_BUILD=1 "-I$out" "-I$root/include" tests/hybrid_tower_actors.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) {throw 'Tower fixture compilation failed'}
    & "./$out/check.exe"
    if ($LASTEXITCODE) {throw 'Tower fixture failed'}
    if ($FixtureOnly) {return}
    $flags=@('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-ffp-contract=off',
             '-isystem','decomp/wwhd_src/include','-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    @'
from pathlib import Path
import sys
sys.path.insert(0, str(Path("tools/decomp_build").resolve()))
from gen import Glue
out = Path(sys.argv[1]).resolve()
glue = Glue(str(Path("decomp").resolve()), str(out), None, no_game=True)
for actor in "bst bst_execute bst_move bst_beam bst_harai bst_kumi bst_paa bdk_exe bdk_move bdk_act bdk_obj bdk_eff bdkobj bomb".split():
    src, _, _ = glue.transform("wwhd_src/d/actor/d_a_"+actor+".cpp")
    if "LocalOf<fork60::tower::Native>" in src or "Stack<fork60::tower::Native>" in src:
        raise RuntimeError(actor + ": transformed game stack does not run the native clock scope")
    (out / (actor+".cpp")).write_text(src,encoding="utf-8")
'@ | & $Python -B - $out
    if ($LASTEXITCODE) { throw 'Tower actor transformation failed' }
    $units=(Get-ChildItem "$out/*.cpp").FullName
    & $Compiler @flags -fsyntax-only @units
    if ($LASTEXITCODE) { throw 'Tower transformed actor syntax failed' }
    Write-Output "Tower autoglue and syntax passed for $($units.Length) units"
} finally { Pop-Location }
