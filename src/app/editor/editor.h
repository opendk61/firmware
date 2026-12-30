#pragma once
// The counterpart of the web editor. Reads and changes the settings, and learns how fast each key was hit. In the
// debug view it sets the lights by hand and watches all raw inputs.
// Protocol: docs/protocol.md
#include "app/assignments/assignments.h"
#include "app/keyboard_settings/keyboard_settings.h"
#include "app/light_settings/light_settings.h"
#include "app/memory/memory.h"
#include "device/panel/types.h"
#include "midi/midi.h"
#include "panel_filter/panel_filter.h"

class Editor {
public:
    Editor(Midi &midi, KeyboardSettings &settings, LightSettings &light_settings, Assignments &assignments,
           Memory &memory);

    bool active() const;                       // debug view: the lights belong to the editor
    bool receive(const MidiMessage &message);  // true = the message was from the editor
    void handle_key(const device::keyboard::Event &event);
    // Call regularly with the time since the last call
    void update(int ms, const device::panel::State &panel, const PanelFilter &filter);
    void show() const;

private:
    struct Light {
        float brightness = 0, target = 0, step_per_ms = 0;
    };

    void change_settings(const uint8_t *data, unsigned length);
    void send_settings();
    void change_assignments(const uint8_t *data, unsigned length);
    void send_assignments();
    void send_version();
    void switch_to(bool new_active);
    void measure_for(int ms);  // 0 = stop
    void set_lights(const uint8_t *data, unsigned length);
    void send_report(const device::panel::State &panel, const PanelFilter &filter);

    Midi &midi;
    KeyboardSettings &settings;
    LightSettings &light_settings;
    Assignments &assignments;
    Memory &memory;
    bool on = false;
    int silent_ms = 0;                     // since the last message from the editor
    int report_keys_ms = 0;                // for this long the editor wants to know every key
    int measure_ms = 0;                    // for this long all keys play with their measured velocity
    int report_ms = 0;                     // since the last report
    uint32_t seen_high = 0, seen_low = 0;  // pin levels since the last report
    Light lights[device::panel::LED_COUNT];
};
