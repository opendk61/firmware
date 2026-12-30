#pragma once
// One LED on a pin of its own. The PWM hardware dims it, so nothing the processor does can make it flicker.
#include <stdint.h>

class PwmLed {
public:
    void init_hardware(uint8_t pin);
    void set_brightness(float brightness);  // 0 to 1, as the eye sees it

private:
    uint8_t pin = 0;
};
