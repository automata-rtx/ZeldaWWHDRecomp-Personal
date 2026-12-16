#pragma once

#include <chrono>
#include <cstdlib>

extern "C" unsigned wwhd_fork_hybrid();

namespace fork::camera_delta {
using Clock = std::chrono::steady_clock;

// One sample per real input step, shared by both views and the player's aim.
// Game rates are expressed per 1/30 s. Never charge loading or paused time.
struct Timebase {
    Clock::time_point last{};
    bool valid = false;
    float elapsed = 0;

    void sample(Clock::time_point now, int steps, bool enabled, bool hybridPair = false) {
        const double frames = std::chrono::duration<double>(now - last).count() * 30.0;
        last = now;
        const bool live = enabled && steps > 1;
        // Hybrid dispatches equal simulation steps on uneven display slots.
        // Integrate the stick on the same clock as its camera timestamps.
        // A positive dt also retains both real steps in the camera engine.
        if (!live) elapsed = 0;
        else if (hybridPair || !valid || !(frames > 0 && frames <= 1.5)) elapsed = 1.0f / steps;
        else elapsed = static_cast<float>(frames);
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
    // The closing tick still belongs to the old pair on a mode switch.
    // Hybrid has a deterministic delta. Scripted stick tests must exercise
    // the same orbit/aim path as a controller, without sampling wall time.
    const bool hybrid = steps == 2 && wwhd_fork_hybrid() == 1;
    timebase.sample(Clock::now(), steps, enabled && (hybrid || !scripted), hybrid);
}
}  // namespace fork::camera_delta
