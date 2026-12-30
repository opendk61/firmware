#pragma once
#include <stdint.h>

namespace device::panel {

// ---- What the elements are called ----
enum ButtonId : uint8_t {
    PEDAL_A_BTN,
    PEDAL_B_BTN,
    SUSTAIN_BTN,
    PERC_THIRD_BTN,
    PERC_FAST_BTN,
    PERC_SOFT_BTN,
    PERC_ON_BTN,
    MANUAL_BTN,
    TYPE_BTN,
    VIBRATO_BTN,
    ROTARY_SPEED_BTN,
    PROG_DOWN_BTN,
    PROG_UP_BTN,
    SHIFT_BTN,
    BUTTON_COUNT
};

// Drawbars from left to right
enum PotiId : uint8_t {
    DRAWBAR_1,
    DRAWBAR_2,
    DRAWBAR_3,
    DRAWBAR_4,
    DRAWBAR_5,
    DRAWBAR_6,
    DRAWBAR_7,
    DRAWBAR_8,
    DRAWBAR_9,
    SWELL,
    REVERB,
    VOLUME,
    DRIVE,
    POTI_COUNT
};

enum LedId : uint8_t {
    TYPE_RING_1_LED,
    TYPE_RING_2_LED,
    TYPE_RING_3_LED,
    TYPE_RING_4_LED,
    TYPE_RING_5_LED,
    TYPE_RING_6_LED,
    MANUAL_UPPER_LED,
    MANUAL_LOWER_LED,
    MANUAL_PEDALS_LED,
    PERC_ON_LED,
    PERC_SOFT_LED,
    PERC_THIRD_LED,
    PERC_FAST_LED,
    TRANSPOSE_LED,
    VIBRATO_LED,
    TYPE_LED,
    ROTARY_SPEED_LED,
    LED_COUNT
};

// ---- How the panel is right now, unfiltered ----
struct State {
    bool buttons[BUTTON_COUNT];  // true = pressed, not debounced
    uint16_t potis[POTI_COUNT];  // 0 to 4095, with noise
    uint32_t poti_round;         // goes up when all potis have been measured again
};

// ---- Where the elements are connected, see config.h ----
struct ButtonField {
    ButtonId id;
    uint8_t bit;  // in the panel's shift register
};

struct PotiField {
    PotiId id;
    uint8_t channel;  // of the multiplexers
};

enum LedOutput : uint8_t {
    SHIFT_BIT,  // index = bit in the panel's shift register
    PWM_PIN,    // index = GPIO, dimmed by the PWM hardware
};

enum LedGroup : uint8_t {
    BARE_LED,    // on its own, next to a button
    BUTTON_LED,  // lights up a button from inside
    LED_GROUP_COUNT
};

struct LedField {
    LedId id;
    LedOutput output;
    uint8_t index;
    LedGroup group;
};

}  // namespace device::panel
