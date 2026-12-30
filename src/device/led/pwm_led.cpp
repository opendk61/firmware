#include "pwm_led.h"
#include "hardware/pwm.h"
#include "led.h"
#include "pico/stdlib.h"

// 125 MHz / 65535 = 1.9 kHz. Fine steps matter more than speed: a dark LED would visibly jump from one to the next.
constexpr uint16_t STEPS = 65535;

void PwmLed::init_hardware(uint8_t new_pin) {
    pin = new_pin;
    pwm_config config = pwm_get_default_config();
    pwm_config_set_wrap(&config, STEPS - 1);                   // counts 0..STEPS-1, so that STEPS is always on
    uint slice = pwm_gpio_to_slice_num(pin) % NUM_PWM_SLICES;  // the compiler does not know that all pins are < 32
    pwm_init(slice, &config, true);
    pwm_set_gpio_level(pin, 0);
    gpio_set_function(pin, GPIO_FUNC_PWM);
}

// The hardware takes over the new value between two pulses
void PwmLed::set_brightness(float brightness) {
    pwm_set_gpio_level(pin, (uint16_t)(led_power(brightness) * STEPS + 0.5f));
}
