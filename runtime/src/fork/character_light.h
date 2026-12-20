// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <array>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <string>

namespace character_light {
enum Index { Enabled, LocalCel, Ambient, Intensity, Rim, Sharpness, Count };
inline constexpr int Preview = Count; // transient, outside the persisted indices
struct Option {
    const char* key;
    const char* label;
    int maximum;
};
inline constexpr Option options[Count] = {
    {"fork.characterLight", "Use custom character lighting", 1},
    {"fork.localCel", "Cel-shaded local lighting", 100},
    {"fork.ambientGradient", "Ambient gradient strength", 100},
    {"fork.localIntensity", "Local light intensity", 150},
    {"fork.rimStrength", "Rim lighting strength", 150},
    {"fork.celSharpness", "Cel transition sharpness", 100},
};
// Publish one coherent preset to the rendering and settings threads.
using Settings = std::array<uint8_t, 8>;
inline constexpr Settings cel{1, 90, 28, 90, 35, 65};
inline constexpr Settings stock{1, 0, 100, 100, 100, 0};
inline std::atomic<Settings> current{cel};
// Latch once per frame so shader lookup, cached materials and uniform uploads
// all observe the same switch, even when the host processes an edit mid-draw.
inline std::atomic<Settings> frame{cel};
inline std::atomic<int64_t> previewUntil{0};
inline void toggle() {
    previewUntil.store(0);
    auto s = current.load();
    Settings next;
    do {
        next = s;
        next[Enabled] = !s[Enabled];
    } while (!current.compare_exchange_weak(s, next));
}
inline int64_t now_ms() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
inline void latch() {
    auto next = current.load();
    const auto until = previewUntil.load();
    next[Preview] = next[Enabled] && until && now_ms() < until;
    frame.store(next);
}
inline bool custom(const Settings& s) {
    return s[Enabled] && s != stock;
}
inline bool compatible(const auto* shader) {
    return !shader || !shader->characterProgram || shader->customCharacter == custom(frame.load());
}

inline void load(const auto& values) {
    auto s = cel;
    for (int i = 0; i < Count; ++i) {
        auto it = values.find(options[i].key);
        if (it == values.end()) continue;
        const auto& value = it->second;
        int n = 0;
        auto end = value.data() + value.size();
        auto result = std::from_chars(value.data(), end, n);
        if (result.ec == std::errc{} && result.ptr == end && n >= 0 && n <= options[i].maximum)
            s[i] = uint8_t(n);
    }
    current.store(s);
    latch();
}
inline void save(auto& values) {
    const auto s = current.load();
    for (int i = 0; i < Count; ++i) values[options[i].key] = std::to_string(s[i]);
}
} // namespace character_light
