// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <string>

namespace gfxvk::ao {
// Only for ProgramKind::OcclusionPixel (1584 bytes, hash c2cae30e906b6255).
// ALU words 160-161 yield R5.x = 1 - saturate(sum * cAOParam1.y).
// EXPORT_DONE writes R5.xyyw. Fade the resulting visibility in R so even
// saturated occlusion responds linearly. Leave the other channels alone.
//
// This program reads only .yz of cAOParam1 (pixel constant register 1).
// Supply strength in its unused .w in the Vulkan upload. Resolve the mapping
// from the decompiler so the GLSL and CPU always use the same byte offset.
// Return -1 without changing the source for an unrecognized translation.
inline int rewrite(std::string& glsl, const auto& offsets, const auto& registers) {
    if (offsets.offset_remapped < 0 || offsets.offset_endOfBlock < offsets.offset_remapped) return -1;
    const auto available = unsigned(offsets.offset_endOfBlock - offsets.offset_remapped);
    for (const auto& entry : registers) {
        if (entry.indexOffset != 16 || entry.mappedIndexOffset % 16) continue;
        if (entry.mappedIndexOffset / 16 >= available / 16) return -1;
        const auto param = "uf_remappedPS[" + std::to_string(entry.mappedIndexOffset / 16) + "]";
        if (glsl.find(param + ".y") == std::string::npos ||
            glsl.find(param + ".w") != std::string::npos) return -1;
        const auto out = glsl.find("passPixelColor0 = ");
        if (out == std::string::npos) return -1;
        const auto end = glsl.find(';', out);
        if (end == std::string::npos) return -1;
        glsl.insert(end + 1,
            "\nfloat wwhdAoStrength = intBitsToFloat(" + param + ".w);\n"
            "if (wwhdAoStrength <= 0.0) passPixelColor0.r = 1.0;\n"
            "else if (wwhdAoStrength < 1.0) passPixelColor0.r = mix(1.0, passPixelColor0.r, wwhdAoStrength);\n");
        return offsets.offset_remapped + int(entry.mappedIndexOffset) + 12;
    }
    return -1;
}
} // namespace gfxvk::ao
