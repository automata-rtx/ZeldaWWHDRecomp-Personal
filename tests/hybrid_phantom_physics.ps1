param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = "build/hybrid-phantom-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    function Export-ActorFunction($unit,$pattern) {
        $src = Get-Content "decomp/wwhd_src/d/actor/d_a_$unit.cpp" -Raw
        $m = [regex]::Matches($src,"(?ms)^$pattern\(.*?^\}")
        if ($m.Count -ne 1) { throw "Cannot isolate $unit $pattern" }
        $m[0].Value
    }
    Export-ActorFunction att 'static BOOL daAtt_Execute' | Set-Content "$out/att.inc"
    & {
        Export-ActorFunction bgn2 'int pos_move'
        Export-ActorFunction bgn2_exec 'static inline int spiderStride'
        Export-ActorFunction bgn2_exec 'static inline void damage_check'
    } | Set-Content "$out/spider.inc"
    # Emulate source glue guest locals for the two matrix operands.
    (Export-ActorFunction bgn3 'void pos_move') -replace 'cXyz (v|out);','gabi::Local<cXyz> tmp_$1; auto& $1=*tmp_$1;' | Set-Content "$out/snake.inc"
    Export-ActorFunction bgn_action 'static inline void body_attack' | Set-Content "$out/puppet.inc"
    # Use the HD angle lookup and the original signed, capped turn.
    $math = Get-Content decomp/wwhd_src/SSystem/SComponent/c_math.cpp -Raw
    $lib = Get-Content decomp/wwhd_src/SSystem/SComponent/c_lib.cpp -Raw
    & {
        [regex]::Match($math,'(?ms)^static u16 atntable.*?^\};').Value
        [regex]::Match($math,'(?ms)^u16 U_GetAtanTable\(.*?^s16 cM_atan2s\(.*?^\}').Value
        [regex]::Match($lib,'(?m)^s32 divideSignedPPC_t60\(.*$').Value
        [regex]::Match($lib,'(?ms)^s16 t60AngleS2Full\(.*?^\}').Value
    } | Set-Content "$out/angles.inc"
    & {
        Export-ActorFunction fgmahou 'static inline f32 target_dist'
        Export-ActorFunction fgmahou 'static inline void aim_at_target'
        Export-ActorFunction fgmahou 'static inline void move'
        # Keep the execute guard, timers, movement, deletion and eye position.
        (Export-ActorFunction fgmahou 'BOOL daFgmahou_Execute') -replace '(?ms)^    mDoExt_baseAnm_play\(.*?(?=^    i_this->eyePos.copy)', ''
    } | Set-Content "$out/volley.inc"
    foreach ($case in 'ATT','SPIDER','SNAKE','SHOT','PUPPET','RECOIL') {
        & $Compiler -std=c++20 -static -O2 -UNDEBUG -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 "-DTEST_$case" "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_phantom_physics.cpp -o "$out/$case.exe"
        if ($LASTEXITCODE) { throw "$case fixture compilation failed" }
        & "./$out/$case.exe"
        if ($LASTEXITCODE) { throw "$case checks failed" }
        Write-Output "PASS Hybrid Phantom/Puppet $case"
    }
} finally { Pop-Location }
