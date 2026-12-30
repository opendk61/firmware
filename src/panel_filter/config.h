#pragma once
// Only values, no logic. Measured on the device: noise up to 11, lower end 8..17, upper end 4080..4095.
#include <stdint.h>

namespace panel_filter {

constexpr uint32_t DEBOUNCE_US = 8000;  // a button must be stable for this long

constexpr int POTI_NOISE = 16;  // smaller movements are ignored
constexpr int POTI_MIN = 32;    // everything below counts as 0 ...
constexpr int POTI_MAX = 4064;  // ... and everything above as 1

}  // namespace panel_filter
