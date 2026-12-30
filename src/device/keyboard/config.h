#pragma once
// Only values, no logic.
#include "types.h"

namespace device::keyboard {

// ---- Wiring ----
constexpr uint8_t CLOCK_PIN = 2;
constexpr uint8_t LATCH_PIN = 3;
constexpr uint8_t DATA_OUT_PIN = 5;  // not used by the keys
constexpr uint8_t DATA_IN_PIN = 4;

// Electrically there are 8 columns with 11 keys each. The first 27 of these 88 keys do not exist.
constexpr int COLUMNS = 8;
constexpr int KEYS_PER_COLUMN = 11;
constexpr int FIRST_KEY_POSITION = 27;
constexpr uint8_t COLUMN_PINS[COLUMNS] = {18, 19, 20, 21, 22, 23, 24, 25};

// ---- Scan ----
constexpr uint32_t COLUMN_ON_US = 4;   // a column needs this long to rise ...
constexpr uint32_t COLUMN_OFF_US = 2;  // ... and to discharge, otherwise neighbours leak through
constexpr uint8_t CONFIRM_SCANS = 3;   // a contact must be closed in this many scans in a row

// ---- Defaults, until load_config() is called ----
constexpr Config DEFAULT_CONFIG = {
    .upper = {.mode = NORMAL, .organ_velocity = 1},
    .lower = {.mode = NORMAL, .organ_velocity = 1},
    .lower_keys = 0,

    .release_us = 1500,
    .stuck_us = 30000,
    .min_travel_us = 400,
    .max_travel_us = 1000000,

    // Found by playing: normal strokes end up a bit below the center
    .velocity = {.custom = false,
                 .in_min = 0.23f,
                 .in_max = 0.74f,
                 .center_in = 0.66f,
                 .center_out = 0.47f,
                 .lower_bias = 0.64f,
                 .upper_bias = 0.61f,
                 .out_min = 0,
                 .out_max = 1},
    .slow_us = 1000000,
    .fast_us = 1000,
    .fallback = 0.63f,  // MIDI 80
};

}  // namespace device::keyboard
