# Offline guest-memory fixture. No assets, emulator or desktop build.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-st-parts'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src = 'decomp/wwhd_src'
    $actor = Get-Content "$src/d/actor/d_a_st.cpp" -Raw
    $actor = $actor -replace '(?s)(static St(?:SphereSource|PartModelIndices|CollisionJoints) \w+) = \{.*?;', '$1;'
    $actor = $actor.Replace('static HIO_c l_HIO;', 'static auto& l_HIO = *gabi::at<HIO_c>(0x38000);')
    $actor = $actor.Replace('static StCollisionJoints cc_j_no;', 'static auto& cc_j_no = *gabi::at<StCollisionJoints>(0x38100);')
    # Only the decorative hair chain needs a render-allocated line array.
    $actor = $actor.Replace('ke_control(i_this);','(void)i_this;')
    $actor | Set-Content "$out/parts.inc" -Encoding utf8
    $flags = @('-std=c++20','-O2','-ffp-contract=off','-funsigned-char','-DGABI_GAME_BUILD=1',
        '-DGABI_T60=1','-Wno-invalid-offsetof','-ffunction-sections','-Wl,--gc-sections',
        "-I$out",'-isystem',"$src/include",'-isystem','decomp/tools/verify/include','-isystem','runtime/include')
    & $Compiler @flags -static tests/hybrid_st_parts.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Parts fixture compilation failed' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Parts fixture failed' }
    foreach ($control in 'gravity','duplicate','stuck-recall','stale-upper','carry',
                          'death-phase','late-jump','last-hit','kick','launch','replay','stolen') {
        $result = & "./$out/check.exe" $control 2>&1
        if ($LASTEXITCODE -ne 1 -or "$result" -notmatch "detected $control ") {
            throw "Control $control failed: $result"
        }
        Write-Output "Rejected $control"
    }
    $global:LASTEXITCODE = 0
} finally { Pop-Location }
