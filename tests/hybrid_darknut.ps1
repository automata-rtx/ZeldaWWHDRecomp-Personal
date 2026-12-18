param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-darknut-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    $src = 'decomp/wwhd_src'
    $tn = Get-Content "$src/d/actor/d_a_tn.cpp" -Raw
    $cc = Get-Content "$src/d/d_cc_s.cpp" -Raw
    function Get-DarknutRegion($pattern,$source=$tn) {
        $matchesFound=[regex]::Matches($source,"(?ms)^$pattern")
        if ($matchesFound.Count -ne 1) { throw "Cannot isolate $pattern" }
        $matchesFound[0].Value
    }
    & {
        Get-DarknutRegion 's32 dCcS::GetRank\(.*?^\}' $cc
        Get-DarknutRegion 'static bool tn_midBody\(.*?^\}'
        Get-DarknutRegion 'static std::unordered_map<u32, u8> s_tnT60CoMasked;.*?^struct TnT60CoMaskAtEnd .*?^\};'
        'static void publish(tn_class* actor) { TnT60CoMaskAtEnd mask{actor};'
        Get-DarknutRegion '    gabi::Local<cXyz> coCenter;.*?^    tn_abi::setCollisionMass\(.*?mCoCyl\), 3\);' |
            ForEach-Object { '    gabi::Local<cXyz> offset;'; $_ }
        '}'
        Get-DarknutRegion 'struct DamageInfo \{.*?^static void tn_guardSample\(.*?^\}'
        'static DamageSetup read(tn_class* actor, DamageInfo* info) { DamageSetup state{}; u32 a=gabi::ea(actor); gabi::Local<cXyz> origin;'
        Get-DarknutRegion '    if \(!bk_t60_first\(\)\) \{\s+if \(bk_t60_pending\(&actor->mDefenceSph\).*?^\}'
        Get-DarknutRegion 'static bool tn_processAirborneAttack\(.*?^\}'
        Get-DarknutRegion 'static bool tn_prepareNormalMovement\(.*?^\}'
        'static bool held(tn_class* i_this, bool t60Held) { float zero=0,blend=10; fopAc_ac_c* player=nullptr;'
        (Get-DarknutRegion '    if \(t60Held && fork60::enemy::pair\(\).*?^    \}') -replace 'return;', 'return true;'
        'return false; }'
    } | Set-Content "$out/darknut.inc"
    $flags=@('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-ffp-contract=off','-Iruntime/include',"-I$out",'-isystem',"$src/include",'-isystem','decomp/tools/verify/include')
    & $Compiler @flags -fsyntax-only "$src/d/actor/d_a_tn.cpp"
    if($LASTEXITCODE){throw 'Darknut syntax failed'}
    & $Compiler @flags -static -O2 tests/hybrid_darknut.cpp -o "$out/check.exe"
    if($LASTEXITCODE){throw 'Darknut fixture compilation failed'}
    & "./$out/check.exe"
    if($LASTEXITCODE){throw 'Darknut checks failed'}
} finally { Pop-Location }
