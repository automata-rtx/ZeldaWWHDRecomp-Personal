// SPDX-License-Identifier: MPL-2.0
#pragma once
#include "character_light.h"
#include "gfx/area_sample.h"
#include <cmath>
#include <cstring>

namespace character_light {
// Standard textured toon pass in cl.sharcfb and several NPC/enemy archives.
// Ignore the last 16 bytes of archive padding after the final texture fetch.
inline bool matches(const void* code, uint32_t size) {
    return size == 1264 && ::gfx::area_sample::program_hash(code, 1248) == 0x07cbee2f9649d1c6ULL;
}

// Two std140 vec4s at the end of the existing Vulkan support block. Keep the
// remapped registers, scale/LOD offsets and descriptor bindings unchanged.
struct Params {
    float localCel, intensity, rim, sharpness;
    float midpoint[3], flatten;
};
static_assert(sizeof(Params) == 32);

inline int rewrite(std::string& src, auto& offsets) {
    if (offsets.offset_remapped != 0 || offsets.offset_endOfBlock < 64) return -1;
    auto block = src.find("uniform ufBlock");
    auto close = src.find("};", block);
    auto ambient = src.find("R2f = passParameterSem5;", close);
    auto rim = src.find("R3f = passParameterSem6;", ambient);
    auto ramp = src.find("R8f.x = (texture(textureUnitPS5,", rim);
    auto light = src.find("R14f.xyz = (texture(textureUnitPS0,", ramp);
    auto end = src.find(';', light);
    auto output = src.find("passPixelColor0 = ", end);
    auto done = src.find(';', output);
    if (done == std::string::npos || src.find("uniform ivec4 uf_remappedPS[4];", block) >= close ||
        src.find("R12f.y = -(R2f.x)", rim) >= ramp ||
        src.find("uf_remappedPS[3].y", end) == std::string::npos) return -1;

    // A brief F1 coverage check, after fog. Preserve alpha and the second output.
    src.insert(done + 1, "\nif (wwhdLight.w < 0.0) passPixelColor0.rgb = vec3(1.0, 0.0, 0.8);\n");
    // Local lights arrive accumulated in RGB. Shape their peak once to keep
    // the hue, leaving a little gradation and the HDR tail above the band.
    // Sharpen the toon lookup before shadow/projection attenuation.
    src.insert(end + 1, R"(
if (wwhdLight.x > 0.0) {
    float peak = max(max(R14f.x, R14f.y), R14f.z);
    if (peak > 0.00001) {
        float band = 0.71 * smoothstep(0.26, 0.44, peak) + 0.08 * peak + 0.92 * max(peak - 1.0, 0.0);
        R14f.xyz *= mix(1.0, band / peak, wwhdLight.x);
    }
}
if (wwhdLight.y != 1.0) R14f.xyz *= wwhdLight.y;
if (wwhdLight.w > 0.0) R8f.x = mix(R8f.x, smoothstep(0.40, 0.60, R8f.x), wwhdLight.w);
)");
    // Alter the ambient endpoint before the game computes lit minus ambient.
    src.insert(src.find(';', rim) + 1, R"(
if (wwhdAmbient.w > 0.0) R2f.xyz = mix(R2f.xyz, wwhdAmbient.xyz, wwhdAmbient.w);
if (wwhdLight.z != 1.0) R3f.w *= wwhdLight.z;
)");
    src.insert(close, "uniform vec4 wwhdLight;\nuniform vec4 wwhdAmbient;\n");
    const int offset = (offsets.offset_endOfBlock + 15) & ~15;
    offsets.offset_endOfBlock = offset + int(sizeof(Params));
    return offset;
}

inline Params params(const Settings& s, const void* view) {
    Params p{0, 1, 1, 0, {}, 0};
    if (!s[Enabled]) return p;
    p.localCel = s[LocalCel] / 100.f;
    p.intensity = s[Intensity] / 100.f;
    p.rim = s[Rim] / 100.f;
    p.sharpness = s[Preview] ? -1.f : s[Sharpness] / 100.f;
    if (view && s[Ambient] < 100) {
        // MdlEnvView.cAmbColor[0..1] at vec4s 23 and 24, in GPU byte order.
        float colors[8];
        std::memcpy(colors, static_cast<const uint8_t*>(view) + 23 * 16, sizeof colors);
        for (int i = 0; i < 3; ++i) {
            p.midpoint[i] = (colors[i] + colors[i + 4]) * 0.5f;
            if (!std::isfinite(p.midpoint[i])) return p;
        }
        p.flatten = (100 - s[Ambient]) / 100.f;
    }
    return p;
}

// Native described draws keep a template of the first draw's support block.
// Its guest copy list knows nothing about the appended host uniforms. Patch
// the template before either uploader can reuse a slice, including verification.
inline bool refresh_described(auto& state, const auto& readParams) {
    const auto* ps = state.ps;
    if (!compatible(ps)) return false; // re-resolve the original/custom pipeline
    if (!ps || ps->characterOffset < 0) return true;
    auto& stage = state.st[1];
    const size_t at = size_t(ps->characterOffset);
    if (!stage.support || at + sizeof(Params) > stage.sup.size()) return false;
    const Params live = readParams(state.st[0]);
    auto* dst = stage.sup.data() + at;
    if (std::memcmp(dst, &live, sizeof live)) {
        std::memcpy(dst, &live, sizeof live);
        stage.supKept = {}; // SUPPORT2's retained upload
        stage.supSubmission = ~0ull; // original uploader
    }
    return true;
}
} // namespace character_light
