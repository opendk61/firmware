#pragma once
// The button for the rotating speaker (Leslie): slow, fast or stopped. Its light turns along,
// or shows the speed as brightness.
#include "app/assignments/assignments.h"
#include "app/light_settings/light_settings.h"

class RotarySpeed {
public:
    RotarySpeed(const Assignments &assignments, const LightSettings &lights);

    // Short press: slow or fast. Held for a second: stop.
    void press();
    void release();
    void receive(uint8_t value);

    void update(int ms);  // call regularly with the time since the last call
    void show() const;

private:
    enum Speed { SLOW, FAST, STOPPED };

    void change(Speed next);
    void send() const;

    const Assignments &assignments;
    const LightSettings &lights;
    Speed speed = SLOW, before_stop = SLOW;
    int held_ms = -1;            // -1 = not held
    float turns_per_second = 0;  // follows slowly, like a real speaker
    float angle = 0;             // 0 to 1
};
