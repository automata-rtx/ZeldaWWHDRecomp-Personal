# Only synthetic memory and host services. Extract the production correction
# and held-push functions, never a game executable, archive or rank table.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-body-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src = 'decomp/wwhd_src'
    $cc = Get-Content "$src/d/d_cc_s.cpp" -Raw
    $dr = Get-Content "$src/c/c_damagereaction.cpp" -Raw
    $link = Get-Content "$src/d/actor/d_a_player_main_03.cpp" -Raw
    $chu = Get-Content "$src/d/actor/d_a_cc_exec.cpp" -Raw
    function Export-BodyFunction($source, $pattern) {
        $found = [regex]::Matches($source, "(?ms)^$pattern")
        if ($found.Count -ne 1) { throw "Cannot isolate $pattern" }
        $found[0].Value
    }
    & {
        Export-BodyFunction $cc 'static constexpr f32 kZeroEps = .*?;'
        Export-BodyFunction $cc 's32 dCcS::GetRank\(.*?^\}'
        Export-BodyFunction $cc 'void dCcS::MoveAfterCheck\(.*?^\}'
        # Supply synthetic guest stack slots in place of the build's ABI lowering.
        $correct = Export-BodyFunction $cc 'void dCcS::SetPosCorrect\(.*?^\}'
        $correct.Replace('cXyz vec1;', 'auto& vec1 = *gabi::at<cXyz>(0x7500);').Replace('cXyz vec2;', 'auto& vec2 = *gabi::at<cXyz>(0x7510);')
        Export-BodyFunction $dr 'struct T60drPush \{.*?^std::unordered_map<.*? t60drPushes;'
        Export-BodyFunction $dr 'static void t60dr_push_step\(.*?^\}'
        Export-BodyFunction $link 'static f32 s_lkCcHold\[3\];.*?^\}'
        Export-BodyFunction $chu 'struct CcT60Push \{.*?^std::unordered_map<.*? s_ccT60Pushes;'
        Export-BodyFunction $chu 'static void cc_t60_push_step\(.*?^\}'
        Export-BodyFunction $chu 'std::unordered_map<u32, u32> s_ccT60AtMasked;'
        Export-BodyFunction $chu 'static inline bool cc_t60_co_masked\(.*?^\}'
        Export-BodyFunction $chu 'static inline void cc_publish_walk\(.*?^\}'
    } | Set-Content "$out/body.inc" -Encoding utf8
    $flags = @('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-ffp-contract=off',
               '-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    & $Compiler @flags -fsyntax-only "$src/d/d_cc_s.cpp" "$src/c/c_damagereaction.cpp" "$src/d/actor/d_a_cc_exec.cpp"
    if ($LASTEXITCODE) { throw 'Body syntax check failed' }
    & $Compiler @flags -static -O2 -Wall -Wextra -Werror -UNDEBUG "-I$out" tests/hybrid_body_contact.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Body compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Body checks failed' }
} finally { Pop-Location }
