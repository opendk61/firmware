#pragma once
// Only values, no logic.
#include "types.h"

namespace device::panel {

// ---- Wiring ----
// One chain of shift registers. In: buttons, out: LEDs
constexpr uint8_t CLOCK_PIN = 6;
constexpr uint8_t LATCH_PIN = 7;
constexpr uint8_t DATA_OUT_PIN = 8;
constexpr uint8_t DATA_IN_PIN = 9;
constexpr int CHAIN_LENGTH = 16;

// 13 potis share one analog input through two multiplexers
constexpr uint8_t MUX_SELECT_PINS[3] = {10, 11, 12};
constexpr uint8_t MUX_ENABLE_LOW_PIN = 13;   // active low, channels 0..7
constexpr uint8_t MUX_ENABLE_HIGH_PIN = 14;  // active low, channels 8..12
constexpr uint8_t MUX_ANALOG_PIN = 26;

constexpr uint8_t POTI_SETTLE_STEPS = 8;  // the voltage needs some time after switching to another poti

constexpr ButtonField BUTTONS[] = {
    {PEDAL_A_BTN, 0},
    {PEDAL_B_BTN, 1},
    {SUSTAIN_BTN, 2},
    {PERC_THIRD_BTN, 3},
    {PERC_FAST_BTN, 4},
    {PERC_SOFT_BTN, 5},
    {PERC_ON_BTN, 7},
    {MANUAL_BTN, 6},
    {TYPE_BTN, 8},
    {VIBRATO_BTN, 9},
    {ROTARY_SPEED_BTN, 10},
    {PROG_DOWN_BTN, 11},
    {PROG_UP_BTN, 12},
    {SHIFT_BTN, 13},
};

constexpr PotiField POTIS[] = {
    {DRAWBAR_1, 2},
    {DRAWBAR_2, 1},
    {DRAWBAR_3, 0},
    {DRAWBAR_4, 3},
    {DRAWBAR_5, 5},
    {DRAWBAR_6, 7},
    {DRAWBAR_7, 6},
    {DRAWBAR_8, 4},
    {DRAWBAR_9, 8},
    {SWELL, 9},
    {REVERB, 10},
    {VOLUME, 11},
    {DRIVE, 12},
};

constexpr LedField LEDS[] = {
    {TYPE_RING_1_LED, SHIFT_BIT, 15, BARE_LED},
    {TYPE_RING_2_LED, SHIFT_BIT, 0, BARE_LED},
    {TYPE_RING_3_LED, SHIFT_BIT, 10, BARE_LED},
    {TYPE_RING_4_LED, SHIFT_BIT, 11, BARE_LED},
    {TYPE_RING_5_LED, SHIFT_BIT, 12, BARE_LED},
    {TYPE_RING_6_LED, SHIFT_BIT, 13, BARE_LED},
    {MANUAL_UPPER_LED, SHIFT_BIT, 2, BARE_LED},
    {MANUAL_LOWER_LED, SHIFT_BIT, 3, BARE_LED},
    {MANUAL_PEDALS_LED, SHIFT_BIT, 4, BARE_LED},
    {PERC_ON_LED, SHIFT_BIT, 1, BUTTON_LED},
    {PERC_SOFT_LED, SHIFT_BIT, 5, BUTTON_LED},
    {PERC_THIRD_LED, SHIFT_BIT, 6, BUTTON_LED},
    {PERC_FAST_LED, SHIFT_BIT, 7, BUTTON_LED},
    {TRANSPOSE_LED, SHIFT_BIT, 8, BARE_LED},
    {VIBRATO_LED, SHIFT_BIT, 9, BUTTON_LED},
    {TYPE_LED, SHIFT_BIT, 14, BUTTON_LED},  // position on the panel not confirmed yet
    {ROTARY_SPEED_LED, PWM_PIN, 15, BUTTON_LED},
};

}  // namespace device::panel
