#include "led.h"

float led_power(float brightness) {
    brightness = brightness < 0 ? 0 : brightness > 1 ? 1 : brightness;
    return brightness * brightness;
}

void Led::set_brightness(float brightness) {
    int steps = (int)(led_power(brightness) * STEPS + 0.5f);
    duty = steps == 0 && brightness > 0 ? 1 : steps;
}
