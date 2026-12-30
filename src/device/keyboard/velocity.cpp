#include "velocity.h"
#include <algorithm>
#include <math.h>

namespace device::keyboard {

static bool is_black(uint8_t key) {
    int note = key % 12;  // key 0 is a C
    return note == 1 || note == 3 || note == 6 || note == 8 || note == 10;
}

// The default curve, in 127 steps of time: very flat up to step 103, then steep.
static float crumar_curve(uint32_t travel_us, uint8_t key) {
    float step_us = is_black(key) ? 1870 : 2130;
    float step = 127 - travel_us / step_us;
    if (step <= 0) return 0;
    float velocity = step <= 103 ? 1 + 31 * powf(step / 103, 1.8f) : 32 + 95 * powf(fminf(1, (step - 103) / 23), 1.6f);
    return velocity / 127;
}

// 0 = slow, 1 = fast. Logarithmic, as the ear expects it: half the time is always the same step faster.
static float speed_from_travel(uint32_t travel_us, const Config &config) {
    float fast = config.fast_us, slow = config.slow_us;
    return logf(slow / travel_us) / logf(slow / fast);
}

// Goes through 0, 1 and, at x = 0.5, through bias
static float bend(float x, float bias) { return x / ((1 / bias - 2) * (1 - x) + 1); }

// From 0 up to the center, and from there up to 1
static float two_parts(float x, const Velocity &v) {
    if (x < v.center_in) return v.center_out * bend(x / v.center_in, v.lower_bias);
    return v.center_out + (1 - v.center_out) * bend((x - v.center_in) / (1 - v.center_in), v.upper_bias);
}

static float custom_curve(uint32_t travel_us, bool measured, const Config &config) {
    const Velocity &v = config.velocity;
    float x = config.fallback;
    if (measured) x = std::clamp((speed_from_travel(travel_us, config) - v.in_min) / (v.in_max - v.in_min), 0.0f, 1.0f);
    return v.out_min + (v.out_max - v.out_min) * two_parts(x, v);
}

float velocity_from_travel(uint32_t travel_us, uint8_t key, const Config &config) {
    bool measured = travel_us >= config.min_travel_us;
    if (config.velocity.custom) return custom_curve(travel_us, measured, config);
    return measured ? crumar_curve(travel_us, key) : config.fallback;
}

}  // namespace device::keyboard
