// SPDX-License-Identifier: MPL-2.0
// Run with fork_shader_merge.ps1. Synthetic pixel translation and vertex view.
#include "cemu_shim.h"
#include "gfx/vulkan/shaders.h"
#include "Cafe/HW/Latte/ISA/RegDefines.h"
#include "cheapib/cheapib.h"
#include "fork/character_shader.h"
#include "gfx/sampler_lod_bias.h"
#include "gfx/sharp_text.h"
#include "gfx/stereo.h"

namespace render { bool sharp_text() { return false; } }
namespace cheapib {
bool g_b1_capturing = false;
int captures = 0;
void b1_src_arm(const void*, int) {}
void b1_src(const void*, uint32_t, const void*) {}
void b1_guest_read(int, uint32_t, uint32_t) {}
void b1_src_reg(const void*, uint32_t, uint32_t, uint32_t) { ++captures; }
}

constexpr uint32_t viewAddress = 0x1000;
using View = std::array<float, 124>;
View guest{}, submitted{};
bool snapshot = false;
const void* ppc_ptr(uint32_t address) {
    assert(address == viewAddress);
    return guest.data();
}
namespace gx2 {
const uint8_t* submitted_uniform_block(uint32_t address, uint32_t bytes) {
    assert(address == viewAddress && bytes == sizeof(View));
    return snapshot ? reinterpret_cast<const uint8_t*>(submitted.data()) : nullptr;
}
}

namespace gfxvk::vk {
#include "shader_merge.inc"
}

static void check(bool custom, bool replacement, bool padded) {
    using namespace gfxvk::vk;
    LatteDecompilerShader dec(LatteConst::ShaderType::Pixel);
    Shader shader;
    shader.dec = &dec;
    shader.mapping.uniformVarsBufferBindingPoint = 0;
    shader.characterProgram = true;
    shader.customCharacter = custom;
    shader.uniforms.offset_remapped = 0;
    shader.uniforms.offset_endOfBlock = padded ? 84 : 64;
    shader.glsl = "uniform ufBlock { uniform ivec4 uf_remappedPS[4];\n";
    if (padded) {
        shader.uniforms.offset_fragCoordScale = 64;
        shader.uniforms.offset_alphaTestRef = 80;
        shader.glsl += "uniform vec4 uf_fragCoordScale; uniform float uf_alphaTestRef;\n";
    }
    shader.glsl += R"(};
        R2f = passParameterSem5; R3f = passParameterSem6;
        R12f.y = -(R2f.x) + lit;
        R8f.x = (texture(textureUnitPS5, uv).x);
        R14f.xyz = (texture(textureUnitPS0, uv).xyz);
        passPixelColor0 = vec4(intBitsToFloat(uf_remappedPS[3].y));)";

    std::vector<uint32_t> regs(0x10000);
    for (uint32_t i = 0; i < 4; ++i)
        dec.list_remappedUniformEntries_register.push_back({32 + i * 16, i * 16});
    for (int i = 0; i < 16; ++i) regs[mmSQ_ALU_CONSTANT0_0 + 8 + i] = 0x12340000 + i;
    regs[Latte::REGADDR::SX_ALPHA_REF] = std::bit_cast<uint32_t>(.75f);
    auto* view = regs.data() + mmSQ_VTX_UNIFORM_BLOCK_START + 2 * 7;
    view[0] = viewAddress;
    view[1] = sizeof(View) - 1;

    const bool edited = custom && !replacement;
    const int base = padded ? 96 : 64;
    const size_t bytes = base + (edited ? 32 : 0);
    const auto original = shader.glsl;
    finish_layout(shader, replacement);
    assert(shader.characterOffset == (edited ? base : -1));
    assert(shader.uniforms.offset_endOfBlock == (edited ? base + 32 : padded ? 84 : 64));
    assert(shader.uniformPlan.built && shader.uniformPlan.bufferSize == bytes);
    if (edited) {
        const auto light = shader.glsl.find("uniform vec4 wwhdLight;");
        const auto ambient = shader.glsl.find("uniform vec4 wwhdAmbient;");
        assert(light < ambient && ambient < shader.glsl.find("};"));
    } else {
        assert(shader.glsl == original);
    }

    // Compare the complete upload against independent std140 values, including
    // the original registers, optional fragment helpers and alignment gap.
    std::vector<uint8_t> expected(bytes), data(bytes, 0xab);
    std::memcpy(expected.data(), &regs[mmSQ_ALU_CONSTANT0_0 + 8], 64);
    if (padded) {
        const float helpers[] = {.5f, .25f, 0, 0, .75f};
        std::memcpy(expected.data() + 64, helpers, sizeof helpers);
    }
    for (bool capture : {false, true}) {
        cheapib::g_b1_capturing = capture; // forces legacy packing despite the built plan
        auto pack = [&](std::array<float, 8> lanes) {
            if (edited) std::memcpy(expected.data() + base, lanes.data(), 32);
            cheapib::captures = 0;
            pack_uniforms_into(regs.data(), shader, data, 2, 4);
            assert(cheapib::captures == (capture ? 4 : 0));
            assert(data.size() == bytes);
            for (size_t i = 0; i < bytes; ++i) {
                if (data[i] == expected[i]) continue;
                std::fprintf(stderr, "%s pack, base %d, byte %zu: expected %02x, got %02x\n",
                             capture ? "legacy" : "fast", base, i, expected[i], data[i]);
                std::exit(1);
            }
        };
        character_light::Settings settings{1, 75, 25, 125, 50, 25};
        character_light::frame.store(settings);
        snapshot = true;
        pack({.75f, 1.25f, .5f, .25f, .375f, .625f, .875f, .75f});
        // Reuse the same shader and scratch after changing both view and settings.
        snapshot = false;
        settings[character_light::Preview] = 1;
        settings[character_light::Intensity] = 50;
        character_light::frame.store(settings);
        pack({.75f, .5f, .5f, -1, .5f, .25f, .125f, .75f});
        --view[1]; // one byte short: no ambient flattening or stale midpoint
        pack({.75f, .5f, .5f, -1, 0, 0, 0, 0});
        ++view[1];
    }
}

int main() {
    // MdlEnvView ambient endpoints at vec4s 23 and 24.
    submitted[92] = .25f; submitted[93] = .5f; submitted[94] = .75f;
    submitted[96] = .5f;  submitted[97] = .75f; submitted[98] = 1;
    guest[96] = 1; guest[97] = .5f; guest[98] = .25f;
    check(true, false, false);
    check(true, false, true);
    check(false, false, true);
    check(true, true, true);
    std::puts("Vulkan character lighting passed (fast and legacy packing)");
}
