# Offline. Use the current actor, model history and viewCalc handoff.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
      [string]$Python="$HOME/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe")
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hybrid_valoo-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src='decomp/wwhd_src'
    $actor=Get-Content -Raw "$src/d/actor/d_a_dr.cpp"
    $boss=Get-Content -Raw "$src/d/actor/d_a_dr2.cpp"
    $interp=Get-Content -Raw runtime/src/interp.cpp
    $executor=Get-Content -Raw "$src/f_pc/f_pc_executor.cpp"
    $arrow=Get-Content -Raw "$src/d/d_wind_arrow.cpp"
    function Read-ValooFunction($source, $prefix) {
        $start=$source.IndexOf($prefix)
        if ($start -lt 0) { throw "Missing $prefix" }
        $end=$source.IndexOf("`n}", $start)
        if ($end -lt 0) { throw "Incomplete $prefix" }
        $source.Substring($start, $end+2-$start)
    }
    @(
        Read-ValooFunction $executor 'static inline bool forkHybridProfile('
        Read-ValooFunction $executor 'int wwhd_t60_proc_converted('
    ) | Set-Content "$out/converted.inc"
    $start=$arrow.IndexOf('if (fork60::enabled())')
    $end=$arrow.IndexOf('mModelInfo.mBtkAnm.entry(', $start)
    $arrow.Substring($start,$end-$start) | Set-Content "$out/wind.inc"
    @(
        Read-ValooFunction $actor 'static BOOL daDr_Draw('
        Read-ValooFunction $actor 'static BOOL daDr_Execute('
    ) | Set-Content "$out/actor.inc"
    @(
        Read-ValooFunction $boss 'static inline void dr_draw('
        Read-ValooFunction $boss 'static BOOL daDr2_Draw('
    ) | Set-Content "$out/boss.inc"
    @(
        Read-ValooFunction $interp 'bool to_quat('
        Read-ValooFunction $interp 'void blend_mtx('
        Read-ValooFunction $interp 'static bool t60_model('
    ) | Set-Content "$out/model.inc"
    $flags=@('-std=c++20','-DGABI_GAME_BUILD=1','-ffp-contract=off','-Wno-invalid-offsetof',
             '-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    & $Compiler -x c -Iruntime/include -c runtime/src/guest_addr_identity.c -o "$out/addr.o"
    if ($LASTEXITCODE) { throw 'Address map compilation failed' }
    & $Compiler @flags -DGABI_T60=1 -DWWHD_DECOMP=1 -D_USE_MATH_DEFINES -Iruntime/src "-I$out" `
        -O1 -static -ffunction-sections -fdata-sections '-Wl,--gc-sections' `
        tests/hybrid_valoo.cpp runtime/src/t60/t60_draw.cpp "$out/addr.o" -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Valoo fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Valoo draw regression' }
    # The desktop rewriter supplies the guest cXyz locals and actor bindings.
@'
from pathlib import Path
import sys
sys.path.insert(0,str(Path("tools/decomp_build").resolve()))
from gen import Glue
out=Path(sys.argv[1]).resolve()
glue=Glue(str(Path("decomp").resolve()),str(out),None,no_game=True)
src,_,_=glue.transform("wwhd_src/d/d_wind_arrow.cpp")
(out/"arrow.cpp").write_text(src, encoding="utf-8")
for unit in ("dr","dr2"):
    src,_,_=glue.transform(f"wwhd_src/d/actor/d_a_{unit}.cpp")
    (out/f"{unit}.cpp").write_text(src, encoding="utf-8")
'@ | & $Python -B - $out
    if ($LASTEXITCODE) { throw 'Valoo transformation failed' }
    foreach ($rate in 0,1) {
        & $Compiler @flags "-DGABI_T60=$rate" -fsyntax-only "$out/dr.cpp" "$out/dr2.cpp" "$out/arrow.cpp"
        if ($LASTEXITCODE) { throw "Valoo actor syntax failed, GABI_T60=$rate" }
    }
} finally { Pop-Location }
