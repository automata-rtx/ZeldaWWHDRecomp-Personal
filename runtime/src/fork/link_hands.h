// SPDX-License-Identifier: MPL-2.0
// The HANDS model has variants for BOTH wrists. Its root cannot describe
// their motion. Link copies the selected wrist matrices into its visible
// slots in d_a_player_main_01.cpp. Repeat that assignment for the drawn pose.
#pragma once
#include <cstdint>
#include <cstring>

namespace fork::link_hands {
constexpr uint32_t kModel = 0xCF4; // daPy_lk_c::mpHandsModel
struct Wrists {
    uint32_t owner = 0, id = 0, model = 0;
    double time = 0;
    struct Joint { uint32_t raw[12], drawn[12]; } left, right;

    void record(uint32_t actor, uint32_t serial, uint32_t body, double w,
                const uint32_t* raw, const uint32_t* drawn, uint32_t count) {
        owner = 0;
        if (count <= 12) return;
        owner = actor;
        id = serial;
        model = body;
        time = w;
        auto copy = [&](Joint& joint, unsigned index) {
            std::memcpy(joint.raw, raw + 12 * index, sizeof joint.raw);
            std::memcpy(joint.drawn, drawn + 12 * index, sizeof joint.drawn);
        };
        copy(left, 8);
        copy(right, 12);
    }

    void apply(uint32_t actor, uint32_t serial, uint32_t body, double w,
               const uint32_t* raw, uint32_t* drawn, uint32_t count) const {
        if (!owner || actor != owner || serial != id || model != body || w != time || count < 11) return;
        // Compare current inputs, even if a newly visible slot had a zero
        // or stale matrix in history. Unrecognised slots keep the normal draw.
        for (unsigned i = 1; i <= 10; ++i) {
            const auto& wrist = i <= 6 ? left : right;
            static constexpr uint32_t zero[12]{};
            if (std::memcmp(raw + 12 * i, wrist.raw, sizeof wrist.raw) == 0 &&
                std::memcmp(wrist.raw, zero, sizeof zero) != 0)
                std::memcpy(drawn + 12 * i, wrist.drawn, sizeof wrist.drawn);
        }
    }
};
} // namespace fork::link_hands
