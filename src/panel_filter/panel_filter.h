#pragma once
// Turns the raw state of the panel into events: debounces the buttons and ignores the noise of the potis.
// No hardware, so it can be tested.
#include <span>
#include <stdint.h>
#include "device/panel/types.h"

class PanelFilter {
public:
    enum Type : uint8_t { BUTTON, POTI };

    struct Event {
        Type type;
        uint8_t id;   // ButtonId or PotiId
        float value;  // button: 1 = pressed, 0 = released. Poti: 0 to 1
    };

    // Call after every panel::update(), now = time_us_32(). Returns what has changed, mostly nothing.
    // The first call reports the position of every poti.
    // The events are valid until the next call.
    std::span<const Event> update(const device::panel::State &state, uint32_t now);

    // The value that was reported last, 0 to 1. Valid after the first update().
    float get_poti(int id) const;

private:
    static constexpr int MEASUREMENTS = 9;  // of every poti, for the average

    struct Button {
        bool pressed = false;
        bool changing = false;        // the contact differs from "pressed" ...
        uint32_t changing_since = 0;  // ... since then
    };

    void update_button(int id, bool contact, uint32_t now);
    void update_potis(const device::panel::State &state);
    void update_poti(int id);
    int average(int id) const;  // of the last measurements, without the highest and lowest
    void report(Type type, int id, float value);

    Button buttons[device::panel::BUTTON_COUNT];
    int potis[device::panel::POTI_COUNT] = {};  // the last reported positions
    uint16_t measurements[device::panel::POTI_COUNT][MEASUREMENTS] = {};
    int next_measurement = 0;  // the oldest one, it is replaced next
    uint32_t poti_round = 0;   // the last one that was used
    bool started = false;      // false = no position is known yet

    Event events[int(device::panel::BUTTON_COUNT) + int(device::panel::POTI_COUNT)] = {};
    int event_count = 0;
};
