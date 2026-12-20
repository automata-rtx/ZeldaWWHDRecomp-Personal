param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hybrid-wizard-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src=Get-Content decomp/wwhd_src/d/actor/d_a_wz.cpp -Raw
    function Export-WizardPath([string]$pattern) {
        $m=[regex]::Matches($src,"(?ms)^$pattern")
        if ($m.Count -ne 1) { throw "Cannot isolate $pattern" }
        $m[0].Value
    }
    & {
        Export-WizardPath 'struct WzStep .*?^\};'
        Export-WizardPath 'BOOL body_atari_check\(.*?^\}'
        Export-WizardPath 'static inline void cpy_u32\(.*?^\}'
        Export-WizardPath 'void next_tama_move\(.*?^\}'
        Export-WizardPath 'static inline void wz_tamaNext\(.*?^\}'
        Export-WizardPath 'void fuwafuwa_calc\(.*?^\}'
        Export-WizardPath 'static void action_dousa\(.*?^\}'
        Export-WizardPath 'static void action_itai\(.*?^\}'
        Export-WizardPath 'static void action_tama_dousa\(.*?^\}'
        Export-WizardPath 'static void wz_motion\(.*?^\}'
        Export-WizardPath 'static bool wz_begin\(.*?^\}'
        # Stub frozen model packet copies only. Keep the actual service gate,
        # actor clocks, BG correction, hit readers and launches.
        Export-WizardPath 'static BOOL daWZ_Execute\(.*?(?=^        /\* frozen:)'
        '        ++icePoses;'
        Export-WizardPath '        if \(!first\) enemy_fire_remove\(.*?^\}'
    } | Set-Content "$out/wizard.inc"
    $src=Get-Content decomp/wwhd_src/c/c_damagereaction.cpp -Raw
    & {
        Export-WizardPath 'static inline s32 t60dr_n\(.*?^\}'
        Export-WizardPath 'static inline u32 t60dr_frame\(.*?^\}  // namespace'
        Export-WizardPath 'static void t60dr_push_step\(.*?^\}'
        Export-WizardPath 'static inline f32 t60dr_arc\(.*?^\}'
        Export-WizardPath 'static bool ice_bg_check\([^;]+?\) \{.*?^\}'
        Export-WizardPath 'static void ice_pos_scale\([^;]+?\) \{.*?^\}'
        # Give the service guest stack storage as in the generated build.
        (Export-WizardPath 'static u32 enemy_ice\(u32 ice\) \{.*?^\}') -replace '(cs?Xyz) (position|scale|direction|offset|angle);','gabi::Local<$1> slot_$2; auto& $2=*slot_$2.get();'
    } | Set-Content "$out/ice.inc"
    & $Compiler -std=c++20 -DGABI_GAME_BUILD=1 -DGABI_T60=1 -ffp-contract=off -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include -isystem runtime/include -static -O2 -UNDEBUG "-I$out" tests/hybrid_wizard.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Wizard compile failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw "Wizard checks failed ($LASTEXITCODE)" }
} finally { Pop-Location }
