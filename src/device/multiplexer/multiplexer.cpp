#include "multiplexer.h"
#include <initializer_list>
#include "hardware/adc.h"

constexpr uint8_t FIRST_ADC_PIN = 26;

Multiplexer::Multiplexer(uint8_t select_0_pin, uint8_t select_1_pin, uint8_t select_2_pin, uint8_t enable_low_pin,
                         uint8_t enable_high_pin, uint8_t analog_pin)
    : select_0_pin(select_0_pin), select_1_pin(select_1_pin), select_2_pin(select_2_pin),
      enable_low_pin(enable_low_pin), enable_high_pin(enable_high_pin), analog_pin(analog_pin) {
    for (uint8_t pin : {select_0_pin, select_1_pin, select_2_pin, enable_low_pin, enable_high_pin}) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_OUT);
    }
    adc_init();
    adc_gpio_init(analog_pin);
    select(0);
}

void Multiplexer::select(int channel) const {
    // Both off while switching, so that two channels are never connected at once
    gpio_put(enable_low_pin, 1);
    gpio_put(enable_high_pin, 1);

    gpio_put(select_0_pin, channel >> 0 & 1);
    gpio_put(select_1_pin, channel >> 1 & 1);
    gpio_put(select_2_pin, channel >> 2 & 1);

    gpio_put(channel < 8 ? enable_low_pin : enable_high_pin, 0);
}

uint16_t Multiplexer::read() const {
    adc_select_input(analog_pin - FIRST_ADC_PIN);
    return adc_read();
}
