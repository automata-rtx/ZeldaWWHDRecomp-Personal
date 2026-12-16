// SPDX-License-Identifier: MPL-2.0
// Standalone checks for the 3x bloom controls and the translation guards.
#include "fork/bloom_shader.h"
#include "gfx/shader_identity.h"
#include <cassert>

using namespace fork_bloom;

static void switching() {
    State quality;
    gfx::SizeClaim target;
    auto chain = gfx::size_request(gfx::ProgramKind::BloomChain);
    auto helper = gfx::size_request(gfx::ProgramKind::BloomHelper);
    target.request(helper, 1);
    assert(target.size == gfx::TargetSize::Internal);
    target.request(chain, 1);
    quality.observe(Horizontal);
    quality.observe(Vertical);
    assert(!quality.latch() && quality.scale() == 1);
    quality.observe(Extract);
    assert(quality.scale() == 1 && quality.latch());
    assert(!quality.latch() && quality.scale() == 3);
    assert(!quality.dense(Unknown, 0, true, 3));
    for (Stage stage : {Extract, Horizontal, Vertical}) {
        assert(quality.dense(stage, 0, true, 3));
        assert(!quality.dense(stage, 1, true, 3));
        assert(!quality.dense(stage, 0, true, 1));
        assert(!quality.dense(stage, 0, false, 3));
    }
    for (int i=0; i<100; ++i) {
        quality.requested = false;
        assert(quality.scale() == 3 && quality.latch());
        assert(!quality.dense(Extract, 0, true, 3));
        quality.requested = true;
        assert(quality.scale() == 1 && quality.latch());
    }
    target.request(helper, 100);
    assert(target.size == gfx::TargetSize::Console);
    target.request({}, 100 + gfx::SizeClaim::kIdleFrames + 1);
    assert(target.size == gfx::TargetSize::Internal);
    quality.observe(Unknown);
    assert(quality.latch() && quality.scale() == 1);
    quality.observe(Extract);
    assert(!quality.latch() && !quality.active.load());
}

// Minimal translated fetch groups. Preserve original code in the false
// branch, reject unknown registers and never patch a shader twice.
static void translation(Stage stage) {
    bool extract = stage == Extract;
    std::string header = "uniform sampler2D textureUnitPS0;\nuniform sampler2D textureUnitPS1;\n"
                         "uniform vec2 uf_tex0Scale;\nvoid main() {\n";
    std::string reads;
    for (char digit : std::string(extract ? "23405671" : "3456012")) {
        const bool aux = extract && std::string("4061").find(digit) != std::string::npos;
        reads += std::string("R") + digit + (aux ? "f.x" : "f.xyzw");
        reads += extract ? " = (wwhdGuestSample(" : " = (texture(";
        reads += aux ? "textureUnitPS1, " : "textureUnitPS0, ";
        if (!extract && digit == '6') reads += stage == Horizontal ? "vec2(R0f.w,R0f.x)" : "vec2(R0f.x,R0f.w)";
        else reads += "vec2(0.)";
        reads += "));\n";
    }
    const auto original = header + reads + "}\n";
    auto bad = original;
    bad[header.size()+1] = '9';
    const auto untouched = bad;
    assert(rewrite(bad, extract) == Unknown && bad == untouched);
    auto text = original;
    assert(rewrite(text, extract) == stage);
    assert(text.find("if (uf_tex0Scale.x < 0.0)") != std::string::npos);
    assert(text.find(reads) != std::string::npos);
    auto once = text;
    assert(rewrite(text, extract) == Unknown && text == once);
}

int main() {
    switching();
    for (auto stage : {Extract, Horizontal, Vertical}) translation(stage);
}
