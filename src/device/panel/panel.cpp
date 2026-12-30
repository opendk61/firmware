#include "panel.h"
#include "config.h"
#include "device/led/led.h"
#include "device/led/pwm_led.h"
#include "device/multiplexer/multiplexer.h"
#include "device/shift_register/shift_register.h"
#include "pico/stdlib.h"

namespace device::panel {

// Each table must have the same order as its names, so that POTIS[SWELL] is the swell pedal
template <class Field, int N> static constexpr bool is_complete(const Field (&fields)[N], int count) {
    for (int i = 0; i < N; i++)
        if (fields[i].id != i) return false;
    return N == count;
}
static_assert(is_complete(BUTTONS, BUTTON_COUNT));
static_assert(is_complete(POTIS, POTI_COUNT));
static_assert(is_complete(LEDS, LED_COUNT));

static const ShiftRegister chain(CLOCK_PIN, LATCH_PIN, DATA_OUT_PIN, DATA_IN_PIN, CHAIN_LENGTH);
static const Multiplexer multiplexer(MUX_SELECT_PINS[0], MUX_SELECT_PINS[1], MUX_SELECT_PINS[2], MUX_ENABLE_LOW_PIN,
                                     MUX_ENABLE_HIGH_PIN, MUX_ANALOG_PIN);

// Every LED uses one of the two, see LEDS
static Led leds[LED_COUNT];
static PwmLed pwm_leds[LED_COUNT];
static float brightnesses[LED_COUNT];
static float dimmings[LED_GROUP_COUNT] = {1, 1};

// Written while reading the hardware, read by get_state(), maybe from the other core
static volatile uint32_t button_bits = 0;
static volatile uint16_t potis[POTI_COUNT];
static volatile uint32_t poti_round = 0;

// Only used while reading the hardware
static uint32_t led_bits = 0;
static int selected_poti = 0;
static uint8_t steps_since_select = 0;

// Reads the selected poti and selects the next one, which can settle until the next time
static void read_selected_poti() {
    potis[selected_poti] = multiplexer.read();
    selected_poti = (selected_poti + 1) % POTI_COUNT;
    if (selected_poti == 0) poti_round = poti_round + 1;
    multiplexer.select(POTIS[selected_poti].channel);
}

void init_hardware() {
    for (const LedField &field : LEDS)
        if (field.output == PWM_PIN) pwm_leds[field.id].init_hardware(field.index);

    // Read everything once, so that the state is complete from the start
    start_sync();
    finish_sync();
    multiplexer.select(POTIS[selected_poti].channel);
    for (int i = 0; i < POTI_COUNT; i++) {
        busy_wait_us_32(10);
        read_selected_poti();
    }
}

// LEDs and buttons share one chain: while the LEDs are written, the buttons are read
void start_sync() { chain.start(led_bits); }

void finish_sync() { button_bits = chain.finish(); }

void prepare_leds() {
    uint32_t bits = 0;
    for (const LedField &field : LEDS)
        if (field.output == SHIFT_BIT && leds[field.id].next()) bits |= 1u << field.index;
    led_bits = bits;
}

void read_poti() {
    if (++steps_since_select < POTI_SETTLE_STEPS) return;
    steps_since_select = 0;
    read_selected_poti();
}

void set_led(LedId id, float brightness) {
    brightnesses[id] = brightness;
    float dimmed = brightness * dimmings[LEDS[id].group];
    if (LEDS[id].output == PWM_PIN) pwm_leds[id].set_brightness(dimmed);
    else leds[id].set_brightness(dimmed);
}

void set_dimming(LedGroup group, float dimming) {
    dimmings[group] = dimming;
    for (const LedField &field : LEDS)
        if (field.group == group) set_led(field.id, brightnesses[field.id]);
}

State get_state() {
    State state;
    uint32_t bits = button_bits;
    for (const ButtonField &field : BUTTONS) state.buttons[field.id] = !(bits >> field.bit & 1);  // pressed = 0
    state.poti_round = poti_round;
    for (int i = 0; i < POTI_COUNT; i++) state.potis[i] = potis[i];
    return state;
}

}  // namespace device::panel
