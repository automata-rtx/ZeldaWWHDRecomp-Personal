// FORK: SDL sensor health is independent of gameplay input and sensor timestamps.
#pragma once
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>

namespace motion {

inline uint64_t sensor_ms() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

struct SensorStream {
    static constexpr uint64_t kFreshMs = 1000;
    bool enabled = false;
    std::optional<uint64_t> seen;
    std::array<float, 3> value{};

    void record(uint64_t now, const float* data) {
        seen = now;
        value = {data[0], data[1], data[2]};
    }
    bool live(uint64_t now) const { return enabled && seen && now - *seen < kFreshMs; }
    std::string reading(uint64_t now, uint64_t started, float scale, const char* unit) const {
        if (!enabled) return "enable failed";
        if (!live(now)) return now - started >= kFreshMs ? "stalled" : "waiting";
        char buf[64];
        std::snprintf(buf, sizeof buf, "%.2f %s (%llu ms ago)", std::hypot(value[0], value[1], value[2]) * scale,
                      unit, (unsigned long long)(now - *seen));
        return buf;
    }
};

struct SensorPair {
    SensorStream gyro, accel;
    uint64_t started = 0, retry_after = 0;
    bool have_accel = false; // only acceleration collected outside capture can reach fusion

    void start(uint64_t now, bool gyro_on, bool accel_on) {
        started = now;
        gyro = SensorStream{gyro_on, {}, {}};
        accel = SensorStream{accel_on, {}, {}};
        have_accel = false;
    }
    bool live(uint64_t now) const { return gyro.live(now) && accel.live(now); }
    std::string status(uint64_t now, const std::string& name) const {
        return (live(now) ? "Receiving motion from " : "Waiting for motion from ") + name +
               ". Gyro " + gyro.reading(now, started, 1, "rad/s") +
               ", accelerometer " + accel.reading(now, started, 1 / 9.80665f, "g") + ".";
    }
    // A restart gives both streams a clean slate but preserves the retry limit.
    bool retry(uint64_t now) {
        if (now < retry_after) return false;
        if (now - gyro.seen.value_or(started) < 2000 && now - accel.seen.value_or(started) < 2000) return false;
        retry_after = now + 5000;
        return true;
    }
    // Returns true only for a gyro event that can drive the virtual GamePad.
    bool sample(uint64_t now, bool is_gyro, const float* data, bool blocked) {
        if (blocked) have_accel = false;
        auto& stream = is_gyro ? gyro : accel;
        if (!stream.enabled) return false;
        if (!std::isfinite(data[0]) || !std::isfinite(data[1]) || !std::isfinite(data[2])) return false;
        stream.record(now, data);
        if (!is_gyro) have_accel = !blocked;
        return is_gyro && have_accel && accel.live(now);
    }
};

// Publish a copy for the popup. Pass nullptr for a controller excluded by host policy.
void report_sensors(uint64_t id, const SensorPair* pair);
} // namespace motion
