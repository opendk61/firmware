#pragma once
// Turns the time between the two contacts into a velocity. No hardware, so it can be tested.
#include "types.h"

namespace device::keyboard {

// 0 to 1. Key 0..60: in Crumar's curve the black keys have a shorter way.
float velocity_from_travel(uint32_t travel_us, uint8_t key, const Config &config);

}  // namespace device::keyboard
