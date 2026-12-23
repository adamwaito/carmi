#pragma once
// Monotonic microsecond time for the engine (64-bit: no wrap in practice).

#include <hardware/timer.h>

#include <cstdint>

namespace carmi::hal {

inline uint64_t nowUs() { return time_us_64(); }

}  // namespace carmi::hal
