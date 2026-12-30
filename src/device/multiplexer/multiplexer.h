#pragma once
// Two 8-channel analog multiplexers on a shared analog input, used like one with 16 channels.
#include "pico/stdlib.h"

class Multiplexer {
public:
    // The enable pins are active low: enable_low for channels 0..7, enable_high for channels 8..15.
    // analog_pin must be one of the ADC pins 26 to 29.
    Multiplexer(uint8_t select_0_pin, uint8_t select_1_pin, uint8_t select_2_pin, uint8_t enable_low_pin,
                uint8_t enable_high_pin, uint8_t analog_pin);

    // Connects a channel, 0 to 15. The voltage needs a few microseconds to settle.
    void select(int channel) const;

    // Measures the selected channel, 0 to 4095.
    uint16_t read() const;

private:
    uint8_t select_0_pin, select_1_pin, select_2_pin, enable_low_pin, enable_high_pin, analog_pin;
};
