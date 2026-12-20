// SPDX-License-Identifier: MPL-2.0
#pragma once
#include <atomic>

namespace fork::scope {
// Preferences only. The caller checks for telescope or Picto Box gyro input.
inline constexpr char precisionKey[] = "fork.precisionGyro";
inline constexpr char fovKey[] = "fork.gyroFov";
inline std::atomic<bool> precisionGyro{false};
inline std::atomic<bool> gyroFov{false};

inline bool precision() { return precisionGyro.load(std::memory_order_relaxed); }
inline bool fov() { return gyroFov.load(std::memory_order_relaxed); }
} // namespace fork::scope
