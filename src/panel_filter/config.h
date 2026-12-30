#pragma once
// Only values, no logic. Measured on the device: noise up to 11, lower end 8..17, upper end 4080..4095.
#include <stdint.h>

namespace panel_filter {

constexpr uint32_t DEBOUNCE_US = 8000;  // a button must be stable for this long

// The position is the average of the last measurements, see PanelFilter::MEASUREMENTS, without this many of the highest
// and of the lowest: up to two wrong ones do not matter. With one every 1.7 ms, it follows about 7 ms later.
constexpr int POTI_IGNORED = 2;

// Smaller movements are ignored. One MIDI value is 32, so none is left out when it is turned slowly.
constexpr int POTI_NOISE = 24;
constexpr int POTI_MIN = 32;    // everything below counts as 0 ...
constexpr int POTI_MAX = 4064;  // ... and everything above as 1

}  // namespace panel_filter
