// SPDX-License-Identifier: MPL-2.0
// Offline test, no game assets required.
#include "../../src/fork/character_shader.h"
#include <cassert>
#include <limits>
#include <map>
#include <vector>

int main() {
    using namespace character_light;
    std::map<std::string, std::string> ini;
    load(ini);
    assert(current.load() == cel);
    struct Shader { bool characterProgram, customCharacter; int characterOffset = -1; };
    const Shader edited{true, true, 64}, vanilla{true, false}, other{false, false};
    assert(compatible(&edited) && !compatible(&vanilla) && compatible(&other));
    auto custom = cel;
    custom[Intensity] = 137;
    custom[Ambient] = 50;
    custom[Rim] = 0;
    custom[Enabled] = 0;
    current.store(custom);
    assert(compatible(&edited)); // changing F1 never splits the frame
    latch();
    assert(compatible(&vanilla) && !compatible(&edited) && compatible(&other));
    current.store(stock);
    latch();
    assert(compatible(&vanilla));
    previewUntil.store(now_ms() + 2000);
    latch();
    assert(compatible(&edited) && params(frame.load(), nullptr).sharpness < 0);
    previewUntil.store(now_ms() - 1);
    latch();
    assert(compatible(&vanilla) && !frame.load()[Preview]);
    current.store(custom);
    save(ini);
    current.store(stock);
    load(ini);
    assert(current.load() == custom);
    ini[options[Rim].key] = "151";
    ini[options[Ambient].key] = "-1";
    ini[options[LocalCel].key] = "20%";
    load(ini);
    assert(current.load()[Rim] == cel[Rim]);
    assert(current.load()[Ambient] == cel[Ambient]);
    assert(current.load()[LocalCel] == cel[LocalCel]);
    assert(current.load()[Intensity] == 137);

    std::array<float, 124> view{};
    view[92] = .25f; view[93] = .5f; view[94] = .75f;
    view[96] = .5f;  view[97] = .5f; view[98] = .25f;
    auto original = params(stock, view.data());
    auto off = params(custom, view.data());
    assert(std::memcmp(&original, &off, sizeof off) == 0);
    assert(off.flatten == 0 && off.rim == 1 && off.intensity == 1 && off.localCel == 0 && off.sharpness == 0);
    custom[Enabled] = 1;
    current.store(custom);
    previewUntil.store(now_ms() + 2000);
    latch();
    toggle();
    assert(frame.load()[Preview]); // the draw already in progress stays consistent
    latch();
    assert(!frame.load()[Enabled] && !frame.load()[Preview] && compatible(&vanilla));
    toggle();
    latch();
    assert(frame.load() == custom && compatible(&edited));
    auto p = params(custom, view.data());
    assert(p.flatten == .5f && p.midpoint[0] == .375f && p.midpoint[1] == .5f && p.midpoint[2] == .5f);
    assert(p.rim == 0 && p.intensity == 1.37f);
    assert(params(custom, nullptr).flatten == 0);
    // Reuse one native material across draws. The guest copy list never
    // writes to bytes 64..95, even when the user requests a highlight.
    struct Stage {
        bool support = true;
        std::vector<uint8_t> sup = std::vector<uint8_t>(96, 0xab);
        int supKept = 1;
        uint64_t supSubmission = 42;
    };
    struct State { const Shader* ps; Stage st[2]{}; } state{&edited};
    auto& ps = state.st[1];
    int reads = 0;
    auto read = [&](const Stage& stage) {
        assert(&stage == &state.st[0]);
        ++reads;
        return params(frame.load(), view.data());
    };
    auto refresh = [&] {
        ps.supKept = 1;
        ps.supSubmission = 42;
        assert(refresh_described(state, read));
        assert(ps.supKept == 0 && ps.supSubmission == ~0ull);
        for (int i = 0; i < 64; ++i) assert(ps.sup[i] == 0xab);
        Params result;
        std::memcpy(&result, ps.sup.data() + 64, sizeof result);
        return result;
    };
    frame.store(custom);
    assert(refresh().intensity == 1.37f);
    ps.supKept = 1;
    ps.supSubmission = 42;
    assert(refresh_described(state, read) && ps.supKept == 1 && ps.supSubmission == 42);
    auto next = custom;
    next[Preview] = 1;
    frame.store(next);
    assert(refresh().sharpness < 0);
    frame.store(custom);
    assert(refresh().sharpness >= 0);
    next = custom;
    next[Intensity] = 25;
    frame.store(next);
    assert(refresh().intensity == .25f);
    view[96] = .75f;
    assert(refresh().midpoint[0] == .5f);
    reads = 0;
    ps.sup.resize(95);
    assert(!refresh_described(state, read));
    frame.store(stock);
    ps.sup.resize(96);
    assert(!refresh_described(state, read));
    state.ps = &vanilla;
    assert(refresh_described(state, read));
    frame.store(custom);
    assert(!refresh_described(state, read));
    state.ps = &other;
    assert(refresh_described(state, read) && reads == 0);
    view[97] = std::numeric_limits<float>::quiet_NaN();
    assert(params(custom, view.data()).flatten == 0);

    struct Layout { int offset_remapped, offset_endOfBlock; };
    const std::string fixture =
        "uniform ufBlock { uniform ivec4 uf_remappedPS[4]; };\n"
        "R2f = passParameterSem5; R3f = passParameterSem6;\n"
        "R12f.y = -(R2f.x) + lit;\n"
        "R8f.x = (texture(textureUnitPS5, uv).x);\n"
        "R14f.xyz = (texture(textureUnitPS0, uv).xyz);\n"
        "float scale = intBitsToFloat(uf_remappedPS[3].y);\n"
        "passPixelColor0 = vec4(scale);";
    for (int bytes : {64, 84}) {
        auto src = fixture;
        Layout layout{0, bytes};
        const int base = bytes == 64 ? 64 : 96;
        assert(rewrite(src, layout) == base && layout.offset_endOfBlock == base + 32);
        assert(src.find("uniform vec4 wwhdLight") < src.find("};"));
        assert(src.find("mix(R2f.xyz") < src.find("R12f.y"));
        assert(src.find("float peak") > src.find("textureUnitPS0"));
        assert(src.find("float peak") < src.find("float scale"));
        assert(src.find("passPixelColor0.rgb") > src.find("passPixelColor0 ="));
    }
    for (const char* token : {"uniform ufBlock", "passParameterSem5", "textureUnitPS0", "textureUnitPS5",
                              "uf_remappedPS[3]", "uf_remappedPS[4]", "passPixelColor0 ="}) {
        auto src = fixture;
        src.erase(src.find(token), 1);
        const auto before = src;
        Layout layout{0, 64};
        assert(rewrite(src, layout) == -1 && src == before && layout.offset_endOfBlock == 64);
    }
}
