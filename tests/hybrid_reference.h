#pragma once

// Sample the stock path at elapsed time, including between stock updates.
// A finer clock changes the sampling times, not the integration rule.
namespace hybridReference {
constexpr double designHz = 30;
constexpr double sampleSeconds = 0.001;

inline double linear(double start, double rate, double seconds) {
    return start + rate * designHz * seconds;
}

struct Vertical {
    double position, velocity;
};

// Vertical times are in 30 Hz ticks. Gravity is signed. Bait moves with
// the incoming speed and has no terminal clamp (daEsa_Execute).
inline Vertical explicitArc(double y, double v, double g, double ticks) {
    return {y + v * ticks + g * ticks * (ticks - 1) / 2, v + g * ticks};
}

// Link and both rock movers update and clamp speed before adding it.
// Sum whole stock moves independently of any substeps. Within one tick
// extend v*t + g*t*(t+1)/2 using the speed change up to the sample,
// limited by the cap. At terminal speed this is a straight line.
inline Vertical semiImplicitArc(double y, double v, double g, double cap, double ticks) {
    while (ticks >= 1) {
        v = v + g < cap ? cap : v + g;
        y += v;
        ticks -= 1;
    }
    const double next = v + g * ticks;
    const double speed = next < cap ? cap : next;
    return {y + v * ticks + (speed - v) * (ticks + 1) / 2, speed};
}
} // namespace hybridReference
