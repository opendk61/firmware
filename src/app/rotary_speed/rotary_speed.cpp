#include "rotary_speed.h"
#include <math.h>
#include "device/panel/panel.h"

using namespace device;

constexpr int HOLD_TO_STOP_MS = 1000;
constexpr float SLOW_TURNS = 0.8f, FAST_TURNS = 6;  // per second
constexpr float SLOW_BRIGHTNESS = 0.5f;             // without the animation

RotarySpeed::RotarySpeed(const Assignments &assignments, const LightSettings &lights)
    : assignments(assignments), lights(lights) {}

void RotarySpeed::press() { held_ms = 0; }

void RotarySpeed::release() {
    if (held_ms < 0) return;  // it was held and has already stopped
    held_ms = -1;
    change(speed == STOPPED ? before_stop : speed == FAST ? SLOW : FAST);
    send();
}

void RotarySpeed::receive(uint8_t value) { change(value < 32 ? SLOW : value <= 96 ? STOPPED : FAST); }

void RotarySpeed::update(int ms) {
    if (held_ms >= 0) held_ms += ms;
    if (held_ms >= HOLD_TO_STOP_MS) {
        held_ms = -1;
        change(STOPPED);
        send();
    }

    float target = speed == FAST ? FAST_TURNS : speed == SLOW ? SLOW_TURNS : 0;
    turns_per_second += (target - turns_per_second) * ms / 1000;
    angle += turns_per_second * ms / 1000;
    if (angle >= 1) angle -= 1;
}

void RotarySpeed::show() const {
    float brightness = speed == FAST ? 1 : speed == SLOW ? SLOW_BRIGHTNESS : 0;
    if (lights.get().rotary_animation) brightness = 0.5f + 0.5f * sinf(angle * 6.2831853f);
    panel::set_led(panel::ROTARY_SPEED_LED, brightness);
}

void RotarySpeed::change(Speed next) {
    if (next == STOPPED && speed != STOPPED) before_stop = speed;
    speed = next;
}

void RotarySpeed::send() const {
    assignments.send(Assignments::ROTARY, speed == FAST ? 127 : speed == STOPPED ? 63 : 0);
}
