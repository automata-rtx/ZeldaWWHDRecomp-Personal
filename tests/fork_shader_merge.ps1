# Offline Vulkan support block regression. Compile only the CPU packing code.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
$exe = Join-Path ([IO.Path]::GetTempPath()) "fork_shader_merge-$([guid]::NewGuid()).exe"
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $file = 'runtime/src/gfx/vulkan/shaders.cpp'
    $source = Get-Content -Raw $file
    function Get-ShaderRegion($pattern) {
        $regions = [regex]::Matches($source, "(?ms)$pattern")
        if ($regions.Count -ne 1) { throw "Cannot isolate $pattern in $file" }
        $regions[0]
    }

    # Preserve decompile() order. Building the plan before the rewrite truncates
    # both appended vec4s even when character_light::rewrite succeeds.
    $rewrite = Get-ShaderRegion '^    if \(shader\.customCharacter\b.*?^    \}'
    $plan = Get-ShaderRegion '^    shader\.uniformPlan = make_uniform_pack_plan\(.*?;'
    $production = & {
        foreach ($name in 'uint64_t hash_bytes', 'UniformPackPlan make_uniform_pack_plan',
                          'character_light::Params character_params', 'void pack_uniforms_into') {
            (Get-ShaderRegion "^$name\(.*?^\}").Value
        }
        'void finish_layout(Shader& shader, bool customLighting) {'
        '    constexpr uint32_t address = 0;'
        $rewrite, $plan | Sort-Object Index | ForEach-Object { $_.Value }
        '}'
    }

    $fixture = Get-Content -Raw tests/fork_shader_merge.cpp
    $fixture.Replace('#include "shader_merge.inc"', ($production -join "`n")) |
        & $Compiler -x c++ - -std=c++20 -static -O1 -Wall -Wextra -Werror -DWWHD_DECOMP_FAST=1 `
            -Iruntime/src -isystem runtime/third_party/cemu -isystem runtime/third_party/fmt/include -o $exe
    if ($LASTEXITCODE) { throw 'Shader merge fixture compilation failed' }
    & $exe
    if ($LASTEXITCODE) { throw 'Vulkan character lighting regression' }
} finally {
    Pop-Location
    if (Test-Path -LiteralPath $exe) { Remove-Item -LiteralPath $exe }
}
