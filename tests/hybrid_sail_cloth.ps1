# Offline draw and upload. No generated game assets required.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference='Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out="build/hybrid_sail_cloth-$PID"
    New-Item -ItemType Directory -Force $out | Out-Null
    function Read-SailBody($source, $prefix) {
        $start=$source.IndexOf($prefix)
        if ($start -lt 0) { throw "Missing $prefix" }
        $end=$source.IndexOf("`n}", $start)
        if ($end -lt 0) { throw "Incomplete $prefix" }
        $source.Substring($start, $end+2-$start)
    }
    $src='decomp/wwhd_src'
    $grid=Get-Content -Raw "$src/d/actor/d_a_grid.cpp"
    @(
        Read-SailBody $grid 'namespace grid_tu {'
        Read-SailBody $grid 'static void copySailLighting('
        (Read-SailBody $grid 'struct MaterialFrame {') + ';'
        Read-SailBody $grid 'static bool textureEqual('
        Read-SailBody $grid 'bool daGrid_c::_draw('
        Read-SailBody $grid 'void daHo_packet_c::updateMaterial('
    ) | Set-Content "$out/grid.inc"
    $interp=Get-Content -Raw runtime/src/interp.cpp
    @(
        Read-SailBody $interp 'static bool hybrid_fractional_end() {'
        Read-SailBody $interp 'float pass_t() {'
        foreach ($fn in 't60_world_time','record_pass','record_blended','record_stamp') {
            $line=[regex]::Match($interp,"(?m)^\w+ $fn\(\) \{[^\r\n]+\}")
            if (!$line.Success) { throw "Cannot isolate $fn" }
            $line.Value
        }
        Read-SailBody $interp 'bool to_quat('
        Read-SailBody $interp 'void blend_mtx('
    ) | Set-Content "$out/interp.inc"
    # MinGW resolves references in unrelated hooks before dead stripping.
    $fx=Get-Content -Raw runtime/src/interp_fx.cpp
    function Read-SailRegion($first,$after) {
        $start=$fx.IndexOf($first)
        $end=$fx.IndexOf($after)
        if ($start -lt 0 -or $end -le $start) { throw "Cannot isolate $first" }
        $fx.Substring($start,$end-$start)
    }
    @(
        $fx.Substring(0,$fx.IndexOf('int trace_left('))
        Read-SailRegion 'float wf(uint32_t' 'PtclState read_ptcl('
        '}'
        Read-SailRegion 'struct PacketField ' '// mDoExt_3DlineMat1'
        Read-SailRegion 'extern "C" void f_021625DC_orig' 'extern "C" void f_0245F638_orig'
    ) | Set-Content "$out/cloth.cpp"
    & $Compiler -x c -Iruntime/include -c runtime/src/guest_addr_identity.c -o "$out/addr.o"
    if ($LASTEXITCODE) { throw 'Address map compilation failed' }
    & $Compiler -std=c++20 -DGABI_GAME_BUILD=1 -DGABI_T60=1 -DWWHD_DECOMP=1 -D_USE_MATH_DEFINES `
        -ffp-contract=off -Wno-invalid-offsetof -isystem "$src/include" -isystem decomp/tools/verify/include `
        -isystem runtime/include -Iruntime/src "-I$out" -O1 -static -ffunction-sections -fdata-sections `
        '-Wl,--gc-sections' tests/hybrid_sail_cloth.cpp "$out/cloth.cpp" runtime/src/t60/t60_draw.cpp `
        "$out/addr.o" -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Sail fixture compilation failed' }
    # Exercise legacy frame-end history and the Hybrid handoff even if the
    # calling shell has a draw diagnostic set. Restore it after both runs.
    $saved=@{}
    try {
        foreach ($name in 'WWHD_T60_DRAW_WORDS','WWHD_T60_DRAW_ALIGN','WWHD_T60_GRID_FRAMEEND',
                           'WWHD_T60_GRID_NRM_WORDS','WWHD_T60_WORDS_FRAMEEND') {
            $saved[$name]=[Environment]::GetEnvironmentVariable($name)
            Set-Item -LiteralPath "Env:$name" -Value '1'
        }
        & "./$out/check.exe"
        $failed=$LASTEXITCODE
        $env:WWHD_T60_DRAW_WORDS='0'
        & "./$out/check.exe" disabled
        if ($LASTEXITCODE -or $failed) { throw 'Sail draw regression' }
    } finally {
        foreach ($name in $saved.Keys) {
            Set-Item -LiteralPath "Env:$name" -Value $saved[$name]
        }
    }
} finally { Pop-Location }
