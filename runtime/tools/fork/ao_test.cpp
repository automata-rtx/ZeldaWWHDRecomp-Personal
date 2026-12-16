// SPDX-License-Identifier: MPL-2.0
// Standalone regression test for the Vulkan AO translation hook.
#include "../../src/fork/ao.h"
#include <array>
#include <cassert>

int main() {
    struct Layout { int offset_remapped, offset_endOfBlock; };
    struct Register { unsigned indexOffset, mappedIndexOffset; };
    constexpr Layout layout{0, 128};
    constexpr std::array regs{Register{16, 0}, Register{0, 16}};
    const std::string original =
        "float x = intBitsToFloat(uf_remappedPS[0].y);\n"
        "passPixelColor0 = wwhd_finite(vec4(x, y, y, w));";
    auto src = original;
    assert(gfxvk::ao::rewrite(src, layout, regs) == 12);
    assert(src.starts_with(original));
    assert(src.find("intBitsToFloat(uf_remappedPS[0].w)") != std::string::npos);
    assert(src.find("passPixelColor0.r = 1.0;") != std::string::npos);
    assert(src.find("mix(1.0, passPixelColor0.r, wwhdAoStrength)") != std::string::npos);
    // A different packing order must move the GLSL access and CPU write together.
    std::string moved = "float x = intBitsToFloat(uf_remappedPS[1].y);\npassPixelColor0 = vec4(x);";
    assert(gfxvk::ao::rewrite(moved, Layout{32, 64}, std::array{Register{16, 16}}) == 60);
    assert(moved.find("intBitsToFloat(uf_remappedPS[1].w)") != std::string::npos);
    // Refuse to patch incomplete or incompatible layouts. Leave the source intact.
    auto rejected = [](std::string shader, Layout offsets, const auto& entries) {
        const auto before = shader;
        assert(gfxvk::ao::rewrite(shader, offsets, entries) == -1);
        assert(shader == before);
    };
    rejected(src, layout, regs);
    rejected(original, {-1, 128}, regs);
    rejected(original, {32, 31}, regs);
    rejected(original, {16, 28}, regs);
    rejected(original, layout, std::array{Register{0, 0}});
    rejected(original, layout, std::array{Register{16, 4}});
    rejected(original + "float used = intBitsToFloat(uf_remappedPS[0].w);", layout, regs);
    rejected("float y = intBitsToFloat(uf_remappedPS[0].y);", layout, regs);
}
