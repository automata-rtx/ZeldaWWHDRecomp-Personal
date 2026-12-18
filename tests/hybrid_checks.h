// SPDX-License-Identifier: MPL-2.0
// Keep independent cases running after a mismatch. A broken fixture
// (bad extraction, invalid setup, etc.) should still fail immediately.
#pragma once
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace hybrid_checks {
struct Group {
    const char* id;
    unsigned checks, failures;
};
inline Group groups[32]{};
inline bool overflow = false;
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 3, 4)))
#endif
inline void hybridCheck(const char* id, bool ok, const char* fmt, ...) {
    for (auto& g : hybrid_checks::groups) {
        if (g.id && std::strcmp(g.id, id)) continue;
        g.id = id;
        ++g.checks;
        if (!ok && ++g.failures <= 6) {
            std::fprintf(stderr, "[%s] ", id);
            va_list args;
            va_start(args, fmt);
            std::vfprintf(stderr, fmt, args);
            va_end(args);
            std::fputc('\n', stderr);
        }
        return;
    }
    if (!hybrid_checks::overflow)
        std::fprintf(stderr, "HYBRID_CHECK group capacity exceeded at %s\n", id);
    hybrid_checks::overflow = true;
}

inline int hybridResults() {
    bool failed = hybrid_checks::overflow || !hybrid_checks::groups[0].id;
    for (const auto& g : hybrid_checks::groups) {
        if (!g.id) break;
        std::printf("HYBRID_CHECK %s %s checks=%u failures=%u\n", g.id,
                    g.failures ? "FAIL" : "PASS", g.checks, g.failures);
        failed |= g.failures != 0;
    }
    return failed ? 1 : 0;
}
