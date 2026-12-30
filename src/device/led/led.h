#pragma once
// One LED that is dimmed by switching it on and off quickly. Does not know how it is connected.
// set_brightness() and next() may be called from different cores.
// For an LED on a pin of its own there is PwmLed.

// Which share of the time an LED must be on. To the eye, half as bright is a quarter of the power.
float led_power(float brightness);

class Led {
public:
    void set_brightness(float brightness);  // 0 to 1, as the eye sees it

    // Call all the time. Returns whether to light up now: at a quarter of the power every fourth call is true.
    bool next() {
        sum += duty;
        if (sum < STEPS) return false;
        sum -= STEPS;
        return true;
    }

private:
    static constexpr int STEPS = 256;  // more = finer dimming, but dark LEDs start to flicker

    volatile int duty = 0;  // 0..STEPS
    int sum = 0;
};
