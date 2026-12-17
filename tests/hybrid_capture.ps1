# The event queue, collision inputs and player state are synthetic.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-capture-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    function Export-Region($unit, $re) {
        $src = Get-Content "decomp/wwhd_src/d/actor/d_a_$unit.cpp" -Raw
        $body = [regex]::Matches($src, "(?ms)$re")
        if ($body.Count -ne 1) { throw "Cannot isolate $re in $unit" }
        $body[0].Value
    }
    & {
        Export-Region mo2 '^static void AtHitCallback\([^\r\n;]+\) \{.*?^\}'
        Export-Region mo2_exec '^constexpr int kMo2T60Slots.*?(?=^\}  // namespace)'
        Export-Region mo2_exec '^static inline s16 mo2_t60_count_value.*?^static inline void mo2_t60_count_end.*?^\}'
        'static bool execute(mo2_class* i_this) { auto* actor = &i_this->actor;'
        Export-Region mo2_exec '^    mo2_t60_count_begin\(i_this\);.*?(?=^    if \(i_this->mDamageReaction.mAction == ACTION_JYUNKAI)'
        'if (bk_t60_end()) mo2_t60_count_end(i_this); return false; }'
        Export-Region player_main_03 '^BOOL daPy_lk_c::checkElecReturnDamage\(.*?^\}'
        'BOOL daPy_lk_c::receive(int damage) {'
        Export-Region player_main_03 '^        u32 atType = \(u32\)mAtCps\[0\].mAtType;.*?if \(type == 2 && procElecDamage_init\(nullptr\)\) \{\s+return TRUE;\s+\}'
        '} } return false; }'
    } | Set-Content "$out/dispatch.inc"
    & $Compiler -std=c++20 -static -Wall -Wextra -Wno-unused-variable -Werror -DGABI_GAME_BUILD=1 -DGABI_T60=1 "-I$out" -isystem decomp/tools/verify/include -isystem runtime/include -isystem decomp/wwhd_src/include tests/hybrid_capture.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Capture and electric response compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Capture and electric response failed' }
} finally { Pop-Location }
