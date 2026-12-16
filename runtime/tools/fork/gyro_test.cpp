// FORK: standalone sensor helper checks. All times are simulated milliseconds.
#include "../../src/fork/gyro.h"
#include <cassert>
#include <limits>

int main() {
    const float turn[] = {0, 1, 0}, gravity[] = {0, 9.81f, 0};
    motion::SensorPair pair;
    pair.start(0, true, true);
    assert(!pair.live(0));
    assert(pair.status(0, "pad") == "Waiting for motion from pad. Gyro waiting, accelerometer waiting.");
    assert(!pair.sample(0, false, gravity, false));
    assert(pair.sample(0, true, turn, false));
    assert(pair.live(0));

    // Capture still refreshes both readings. Neither can prime gameplay after capture.
    assert(!pair.sample(1500, false, gravity, true));
    assert(!pair.sample(1500, true, turn, true));
    assert(pair.status(1503, "pad") == "Receiving motion from pad. Gyro 1.00 rad/s (3 ms ago), accelerometer 1.00 g (3 ms ago).");
    assert(pair.live(2100) && !pair.retry(2100));
    assert(!pair.sample(2101, true, turn, false));
    assert(!pair.sample(2102, false, gravity, false));
    assert(pair.sample(2103, true, turn, false));

    // Gyro alone cannot keep stale acceleration in use, or mask a stall.
    assert(!pair.sample(3102, true, turn, false));
    assert(!pair.live(3102));
    assert(pair.status(3102, "pad").find("accelerometer stalled") != std::string::npos);
    assert(!pair.retry(4101));
    assert(!pair.sample(4102, true, turn, false));
    assert(pair.retry(4102));
    pair.start(4102, true, true);
    assert(!pair.sample(4103, true, turn, false));
    assert(!pair.accel.seen);
    assert(!pair.sample(4104, false, gravity, false));
    assert(pair.sample(4105, true, turn, false));

    // Acceleration alone cannot hide gyro loss. Restart preserves the cooldown.
    assert(!pair.sample(9101, false, gravity, false));
    assert(!pair.retry(9101));
    assert(pair.status(9101, "pad").find("Gyro stalled") != std::string::npos);
    assert(pair.retry(9102));
    pair.start(9102, false, true);
    assert(!pair.sample(9103, false, gravity, false));
    assert(!pair.sample(9104, true, turn, false));
    assert(!pair.live(9104) && !pair.gyro.seen);
    assert(pair.status(9104, "pad").find("Gyro enable failed") != std::string::npos);
    assert(pair.retry(14102));

    // A broken stream that never produces a valid first sample is retried too.
    const float bad[] = {0, std::numeric_limits<float>::quiet_NaN(), 0};
    pair.start(14102, true, true);
    assert(!pair.sample(19101, false, bad, false));
    assert(!pair.sample(19102, true, turn, false));
    assert(!pair.live(19102) && pair.retry(19102));
}
