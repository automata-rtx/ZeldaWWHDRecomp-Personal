#pragma once

#include <chrono>
#include <cstdlib>

namespace fork::camera_delta {
using Clock = std::chrono::steady_clock;

// One sample per real input step, shared by both views and the player's aim.
// Game rates are expressed per 1/30 s. Never charge loading or paused time.
struct Timebase {
    Clock::time_point last{};
    bool valid = false;
    float elapsed = 0;

    void sample(Clock::time_point now, int steps, bool enabled) {
        const double frames = std::chrono::duration<double>(now - last).count() * 30.0;
        last = now;
        const bool live = enabled && steps > 1;
        elapsed = !live ? 0.0f : valid && frames > 0 && frames <= 1.5
                                     ? static_cast<float>(frames) : 1.0f / steps;
        valid = live;
    }
};

inline Timebase timebase;
inline bool synthetic = false;

inline void begin(int steps, bool scripted) {
    static const bool enabled = [] {
        const char* v = std::getenv("WWHD_FORK_CAMERA_DT");
        return !v || std::atoi(v) != 0;
    }();
    timebase.sample(Clock::now(), steps, enabled && !scripted);
}
}  // namespace fork::camera_delta
