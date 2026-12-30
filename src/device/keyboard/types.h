#pragma once
#include <stdint.h>

namespace device::keyboard {

constexpr int KEYS = 61;

enum Type : uint8_t { ON, OFF };

enum Mode : uint8_t {
    NORMAL,  // both contacts, the time between them is the velocity
    ORGAN,   // the upper contact alone, always with the same velocity
    MODE_COUNT
};

struct Event {
    Type type;
    uint8_t key;         // 0..60, from left to right
    float velocity;      // 0 to 1, for OFF always 0
    uint32_t travel_us;  // time between the two contacts, 0 = not measured
};

// Maps how fast a key goes down (in) to the velocity (out). 0 to 1, unless noted.
struct Velocity {
    bool custom;           // false = Crumar's curve, and the other values are not used
    float in_min, in_max;  // slower is as quiet as it gets, faster is as loud as it gets
    // The center splits the curve in two parts, each with its own bias. Relative to in and out: 0.5 = halfway
    float center_in, center_out;
    float lower_bias, upper_bias;  // the output halfway through the part: 0.5 = straight, more = louder
    float out_min, out_max;
    bool operator==(const Velocity &) const = default;
};

// What can differ between the two parts of a split keyboard
struct Part {
    Mode mode;
    float organ_velocity;  // 0 to 1
};

// Everything that can be changed while the device is running
struct Config {
    Part upper, lower;
    uint8_t lower_keys;  // how many of the lowest keys belong to the lower part, 0 = the keyboard is not split

    // Timings
    uint32_t release_us;     // a key is released when both contacts have been open for this long
    uint32_t stuck_us;       // the same, if the lower contact hangs
    uint32_t min_travel_us;  // faster is mechanically impossible, so the measurement is wrong
    uint32_t max_travel_us;  // slower makes no sound, like on a piano. Only where the velocity is measured

    // Velocity, where it is measured
    Velocity velocity;
    uint32_t slow_us;  // travel time that counts as in = 0
    uint32_t fast_us;  // travel time that counts as in = 1
    float fallback;    // used when the travel time could not be measured
};

inline const Part &part_of(uint8_t key, const Config &config) {
    return key < config.lower_keys ? config.lower : config.upper;
}

}  // namespace device::keyboard
