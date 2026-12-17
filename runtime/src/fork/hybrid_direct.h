// FORK: Hybrid's camera preference is independent of built-in mod profiles.
#pragma once
#if WWHD_DECOMP
#include "hybrid.h"
#include "../overlay/hostui.h"
#endif

namespace fork_camera {
#if WWHD_DECOMP
inline constexpr char key[] = "fork.hybridDirectCamera";
inline constexpr char env[] = "WWHD_MOD_DIRECT_CAMERA";
inline std::atomic<bool> direct{[] {
    const char* value = std::getenv(env);
    return !value || std::atoi(value) != 0;
}()};
inline bool selected() { return fork::hybrid::requested(); }
inline void load() {
    std::string value;
    if (!std::getenv(env) && hostui::get(key, value) && (value == "0" || value == "1"))
        direct.store(value == "1");
}
inline void save(bool on) {
    direct.store(on);
    hostui::set(key, on ? "1" : "0");
}
inline bool enabled(bool profile) {
    return fork::hybrid::active() ? direct.load(std::memory_order_relaxed) : profile;
}
inline bool checked(bool profile) { return selected() ? direct.load() : profile; }
#else
inline bool enabled(bool profile) { return profile; }
inline bool checked(bool profile) { return profile; }
#endif
} // namespace fork_camera
