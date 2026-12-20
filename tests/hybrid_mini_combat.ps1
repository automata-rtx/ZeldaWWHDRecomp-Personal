# Offline. Exercise the Windows source rewrite without opening any game files.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
      [string]$Python='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/python/bin/python.exe',
      [switch]$MothulaOnly)
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hybrid_mini_combat-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $flags=@('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-ffp-contract=off',
             '-isystem','decomp/wwhd_src/include','-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    $actors=if ($MothulaOnly) { 'gm','ks','ks_exec' } else { 'daiocta','daiocta_eye','wz','gm','ks','ks_exec','st' }
    if ($MothulaOnly) { $flags += '-DMINI_MOTHULA_ONLY' }
    @'
from pathlib import Path
import sys
sys.path.insert(0, str(Path("tools/decomp_build").resolve()))
from gen import Glue
out = Path(sys.argv[1]).resolve()
glue = Glue(str(Path("decomp").resolve()), str(out), None, no_game=True)
for actor in sys.argv[2:]:
    src, _, _ = glue.transform("wwhd_src/d/actor/d_a_"+actor+".cpp")
    (out / (actor+".cpp")).write_text(src,encoding="utf-8")
'@ | & $Python -B - $out @actors
    if ($LASTEXITCODE) { throw 'Mini actor transformation failed' }
    foreach ($actor in $actors) {
        & $Compiler @flags -fsyntax-only "$out/$actor.cpp"
        if ($LASTEXITCODE) { throw "$actor syntax failed" }
    }
    function Export-MiniPath([string]$actor,[string]$pattern) {
        $src=Get-Content "decomp/wwhd_src/d/actor/d_a_$actor.cpp" -Raw
        $match=[regex]::Matches($src.Replace("`r",''),"(?ms)^$pattern")
        if ($match.Count -ne 1) { throw "Cannot isolate $actor $pattern" }
        $match[0].Value
    }
    & {
        if ($MothulaOnly) { return }
        Export-MiniPath wz 'struct WzStep .*?^\};'
        Export-MiniPath wz 'BOOL body_atari_check\(.*?^\}'
        # Run the native cast action, isolating setup and teleport.
        Export-MiniPath wz 'static void action_dousa\(.*?^  switch \(i_this->mMode\) \{'
        Export-MiniPath wz '  case 5: \{\n    u32 em = wz_cbEmitter\(i_this, 3\);.*?(?=^  case 6:)'
        '    default: std::abort(); } body_atari_check(i_this); }'
        Export-MiniPath wz 'static void action_itai\(.*?(?=^  auto setDeathSwitches)'
        Export-MiniPath wz '  auto slow = .*?(?=^    case 20:)'
        '    default: std::abort(); } };'
        Export-MiniPath wz '  damageState\(\);.*?^\}'
        Export-MiniPath wz 'static inline void cpy_u32\(.*?^\}'
        Export-MiniPath wz 'void next_tama_move\(.*?^\}'
        Export-MiniPath wz 'static inline void wz_tamaNext\(.*?^\}'
        Export-MiniPath wz 'void fuwafuwa_calc\(.*?^\}'
        Export-MiniPath wz 'static void action_tama_dousa\(.*?(?=^  if \(st == 0x66\))'
        '  std::abort(); }'
        Export-MiniPath wz 'static void wz_motion\(.*?^\}'
        Export-MiniPath wz 'static bool wz_begin\(.*?^\}'
        # Omit the partner search, lighting and ice service. Keep guard, switch,
        # action dispatch, timer ownership, movement and registration.
        Export-MiniPath wz 'static BOOL daWZ_Execute\(.*?(?=^  if \(\(s16\)l_debug.mHoldPartner)'
        Export-MiniPath wz '  for \(int i = 0; i < 5; i\+\+\) \{\n    s16 t = wz::state.*?^  draw_SUB\(i_this\);'
        '  return TRUE; }'
    } | Set-Content "$out/wz.inc"
    & {
        Export-MiniPath gm 'struct GmGroundStep .*?^\};'
        Export-MiniPath gm 'struct GmWall .*?^\};'
        Export-MiniPath gm 'struct GmEffects .*?^\};'
        Export-MiniPath gm 'static inline void gm_zeroWingPhases\([^;]*?\) \{.*?^\}'
        Export-MiniPath gm 'static void gm_emit\(.*?^\}'
        Export-MiniPath gm 'static void gm_countProtection\(.*?^\}'
        Export-MiniPath gm 'static BOOL gm_bodyHit\(.*?^\}'
        Export-MiniPath gm 'BOOL ks_set_rtn\(.*?^\}'
        Export-MiniPath gm 'static void gm_wallMotion\(.*?^\}'
        Export-MiniPath gm 'static void gm_flyDamage\(.*?^\}'
        Export-MiniPath gm 'static inline void gm_uchiwaOscillation\(.*?^\}'
        Export-MiniPath gm 'static inline void action_uchiwa_dousa\(.*?^\}'
        Export-MiniPath gm 'static inline void action_hane_rakka\(.*?^\}'
        Export-MiniPath gm 'static inline void action_dousa\(.*?^\}'
        Export-MiniPath gm 'static void gm_groundMotion\(.*?^\}'
        Export-MiniPath gm 'static void gm_groundAction\(.*?(?=^    case 100:)'
        '    default: std::abort(); }'
        Export-MiniPath gm '    actor->mBtNowFrame = 1000.0f;\n    state = actor->mActionState;\n    if \(\(u32\)\(\(s32\)state - 74\).*?^\}'
        Export-MiniPath gm 'static void gm_shapes\(.*?^\}'
        Export-MiniPath gm 'struct GmDiveSample .*?^\};'
        Export-MiniPath gm 'struct GmStep .*?^\};'
        Export-MiniPath gm 'static float gm_drag\(.*?^\}'
        Export-MiniPath gm 'static bool gm_rebound\(.*?^\}'
        Export-MiniPath gm 'static void gm_diveClock\(.*?^\}'
        Export-MiniPath gm 'static inline void action_totugeki\(.*?^    switch \(state\) \{'
        Export-MiniPath gm '    case 30:\n        gm_zeroWingPhases.*?(?=^    \}\n    if \(!hitWall\))'
        '    default: std::abort(); } }'
        Export-MiniPath gm 'static void gm_finishDive\(.*?^\}'
        Export-MiniPath gm 'static void gm_airHalf\(.*?^\}'
        Export-MiniPath gm 'static void gm_travel\(.*?^\}'
        Export-MiniPath gm 'static void gm_windLeg\(.*?^\}'
        Export-MiniPath gm 'static bool gm_contact\(.*?^\}'
        Export-MiniPath gm 'static void gm_command\(.*?^\}'
        Export-MiniPath gm 'static void gm_finish\(.*?^\}'
        Export-MiniPath gm 'static bool gm_begin\(.*?^\}'
        Export-MiniPath gm 'BOOL daGM_Execute\(.*?^\}'
    } | Set-Content "$out/gm.inc"
    & {
        if ($MothulaOnly) { return }
        Export-MiniPath daiocta 'struct OctRise .*?^\};'
        Export-MiniPath daiocta 'static void oct_rise\(.*?^\}'
        Export-MiniPath daiocta 'struct OctMotion .*?^\}'
        Export-MiniPath daiocta_eye 'void daDaiocta_Eye_c::checkTgHit\(.*?^\}'
        Export-MiniPath daiocta_eye 'BOOL daDaiocta_Eye_c::_execute\(.*?^    if \(!half \|\| !sample.reacted\) modeProcCall\(\);'
        '    return 0; }'
    } | Set-Content "$out/oct.inc"
    & {
        Export-MiniPath ks_exec 'struct KsRide .*?^\};'
        Export-MiniPath ks_exec 'static void ks_rideBegin\(.*?^\}'
        Export-MiniPath ks_exec 'struct KsThrow .*?^\};'
        Export-MiniPath ks_exec 'static void ks_damp\(.*?^\}'
        Export-MiniPath ks_exec 'static inline void action_dousa_move\(.*?^\}'
        Export-MiniPath ks_exec 'static inline void action_kougeki_move\(.*?^\}'
        Export-MiniPath ks_exec 'static inline void action_kaze_move\(.*?^\}'
        Export-MiniPath ks_exec 'struct KsJump .*?; \};'
        Export-MiniPath ks_exec 'static void ks_jumpLeg\(.*?^\}'
        Export-MiniPath ks_exec 'static bool ks_jumpBegin\(.*?^\}'
        Export-MiniPath ks_exec 'static void ks_jumpContact\(.*?^\}'
    } | Set-Content "$out/ks.inc"
    & $Compiler @flags -static -O2 -UNDEBUG "-I$out" tests/hybrid_mini_combat.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Mini combat fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw "Mini combat fixture failed ($LASTEXITCODE)" }
} finally { Pop-Location }
