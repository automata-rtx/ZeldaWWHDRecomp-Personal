# Offline only. Link the production timebase and sound gate against
# the scene collision block, field pickup and interpolation sound hooks.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
      [string]$Python = 'python')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-pickup-audio-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src = 'decomp/wwhd_src'
    function Export-AudioBlock($source, $pattern) {
        $found = [regex]::Matches($source, "(?ms)$pattern")
        if ($found.Count -ne 1) { throw "Cannot isolate $pattern" }
        $found[0].Value
    }
    # Use the same local-variable rewrite as the packaged game. A plain
    # guest local can compile yet never call a host guard's constructor.
    @'
from pathlib import Path
import sys
sys.path.insert(0, str(Path("tools/decomp_build").resolve()))
from gen import Glue
out = Path(sys.argv[1]).resolve()
glue = Glue(str(Path("decomp").resolve()), str(out), None, no_game=True)
scene, _, _ = glue.transform("wwhd_src/d/d_s_play_8.cpp")
(out / "scene.cpp").write_text(scene, encoding="utf-8")
'@ | & $Python -B - $out
    if ($LASTEXITCODE) { throw 'Scene transformation failed' }
    $scene = Get-Content "$out/scene.cpp" -Raw
    Export-AudioBlock $scene '^    const bool simulate = .*?(?=^    if \(simulate &&)' |
        Set-Content "$out/collision.inc" -Encoding utf8
    $request = Get-Content "$src/f_op/f_op_scene_req.cpp" -Raw
    $manager = Get-Content "$src/f_op/f_op_scene_mng.cpp" -Raw
    & {
        Export-AudioBlock $request '^u32 fopScnRq_Request\(.*?^\}'
        Export-AudioBlock $manager '^BOOL fopScnM_ChangeReq\(.*?^\}'
        Export-AudioBlock $scene '^static inline s32 wipe\(.*?^\}'
        Export-AudioBlock $scene '^static inline void set_scene_name\(.*?^\}'
        Export-AudioBlock $scene '^static void change_stage\(.*?^\}'
        'static void drawStage(scene_class* i_this) { const bool simulate = fork60::step();'
        Export-AudioBlock $scene '^    if \(simulate &&.*?^        change_stage\(i_this\);'
        '}'
    } | Set-Content "$out/stage.inc" -Encoding utf8
    $item = Get-Content "$src/d/actor/d_a_item.cpp" -Raw
    & {
        [regex]::Matches($item, '(?ms)^enum \{.*?\};') | ForEach-Object { $_.Value }
        '#include "d/actor/d_a_item_hybrid.h"'
        foreach ($name in 'itemGetCallBack','daItem_c::checkPlayerGet','daItem_c::itemGetExecute') {
            Export-AudioBlock $item "^(?:static )?(?:BOOL|void) $name\([^;{]*\) \{.*?^\}"
        }
    } | Set-Content "$out/pickup.inc" -Encoding utf8
    $wrapper = Get-Content "$src/m_Do/m_Do_audio.cpp" -Raw
    Export-AudioBlock $wrapper '^static u32 mDoAud_seStartDefault\(.*?^\}' |
        Set-Content "$out/wrapper.inc" -Encoding utf8
    $interp = Get-Content runtime/src/interp.cpp -Raw
    Export-AudioBlock $interp '^static bool se_held\(.*?^extern "C" void hook_025E1AA4[^\r\n]*' |
        Set-Content "$out/hooks.inc" -Encoding utf8
    $flags = @('-std=c++20','-O2','-UNDEBUG','-ffp-contract=off','-fvisibility=hidden','-fvisibility-inlines-hidden',
               '-DWWHD_DECOMP=1','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-Wno-invalid-offsetof',
               "-I$out",'-Iruntime/src','-Iruntime/include','-isystem',"$src/include",'-isystem','decomp/tools/verify/include')
    & $Compiler @flags -static tests/hybrid_stage_change.cpp -o "$out/stage.exe"
    if ($LASTEXITCODE) { throw 'Stage change compilation failed' }
    & "./$out/stage.exe"
    if ($LASTEXITCODE) { throw 'Stage change checks failed' }
    & $Compiler @flags -static runtime/src/t60/t60.cpp runtime/src/t60/t60_audio.cpp tests/hybrid_pickup_audio.cpp `
        -x c++ tests/hybrid_pickup_audio.h -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Pickup audio compile or link failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Pickup audio test failed' }
} finally { Pop-Location }
