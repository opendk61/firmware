#include "editor.h"
#include <math.h>
#include <string.h>
#include "device/keyboard/config.h"
#include "device/keyboard/keyboard.h"
#include "device/panel/config.h"
#include "device/panel/panel.h"
#include "global/system.h"
#include "global/version.h"

using namespace device;

static const uint8_t HEADER[3] = {0x7D, 0x44, 0x4B};
enum Command : uint8_t {
    BOOTLOADER = 0x05,
    DEBUG = 0x07,
    LAMP = 0x08,
    GET_SETTINGS = 0x10,
    CHANGE_SETTINGS = 0x11,
    GET_ASSIGNMENTS = 0x12,
    CHANGE_ASSIGNMENTS = 0x13,
    SELECT_PRESET = 0x14,
    GET_VERSION = 0x15,
    MEASURE = 0x16,
    RAW = 0x47,
    SETTINGS = 0x50,
    KEY = 0x51,
    ASSIGNMENTS = 0x52,
    VERSION_REPLY = 0x53
};
// Never reuse a number, so that old editors and new firmware understand each other
enum Setting : uint8_t {
    CHANNEL = 1,
    MODE = 2,
    TRANSPOSE = 3,
    OCTAVE = 4,
    CUSTOM_VELOCITY = 5,
    IN_MIN = 6,
    IN_MAX = 7,
    OUT_MIN = 9,
    OUT_MAX = 10,
    CENTER_IN = 13,
    CENTER_OUT = 14,
    LOWER_BIAS = 15,
    UPPER_BIAS = 16,
    ROTARY_ANIMATION = 17,
    BARE_LEDS = 18,
    BUTTON_LEDS = 19,
    CONTROL_CHANNEL = 20,
    SPLIT = 22,
    SPLIT_KEY = 23,
    LOWER_CHANNEL = 24,
    LOWER_OCTAVE = 25,
    LOWER_MODE = 26,
    ORGAN_VELOCITY = 28,
    LOWER_ORGAN_VELOCITY = 29,
    PRESET = 30  // is only sent, SELECT_PRESET changes it
    // Retired: 8 bias, 11 drive, 12 comp, 21 and 27 channels of a second layer
};
constexpr int ZERO = 64;  // values that can be negative are shifted by this

// 0 to 1 is sent as 0 to 100, and velocities as MIDI values
static uint8_t to_percent(float value) { return (uint8_t)(value * 100 + 0.5f); }
static uint8_t to_midi(float value) { return (uint8_t)(value * 127 + 0.5f); }

constexpr int REPORT_EVERY_MS = 40;
constexpr int TIMEOUT_MS = 5000;  // for everything the editor only borrows: it may be gone without a word
constexpr int REPORT_KEYS_MS = 2000;  // after the last time the settings were read

// The protocol counts lamps by their bit in the shift register, 16 is the one with a pin of its own
constexpr int ROTARY_LAMP = 16;
static int lamp_number(const panel::LedField &led) { return led.output == panel::SHIFT_BIT ? led.index : ROTARY_LAMP; }

Editor::Editor(Midi &midi, KeyboardSettings &settings, LightSettings &light_settings, Assignments &assignments,
               Memory &memory)
    : midi(midi), settings(settings), light_settings(light_settings), assignments(assignments), memory(memory) {}

bool Editor::active() const { return on; }

bool Editor::receive(const MidiMessage &message) {
    if (message.type != MidiMessage::SYSEX || message.length < 4 || memcmp(message.body, HEADER, 3) != 0) return false;
    uint8_t command = message.body[3];
    const uint8_t *data = message.body + 4;
    unsigned length = message.length - 4;

    silent_ms = 0;
    if (command == DEBUG && length == 1) switch_to(data[0]);
    if (command == MEASURE && length == 1) measure_for(data[0] ? TIMEOUT_MS : 0);
    if (command == LAMP && on) set_lights(data, length);
    if (command == SELECT_PRESET && length == 1) memory.select(data[0] - 1);
    if (command == CHANGE_SETTINGS) change_settings(data, length);
    if (command == GET_SETTINGS || command == CHANGE_SETTINGS || command == SELECT_PRESET) {
        send_settings();
        report_keys_ms = REPORT_KEYS_MS;
    }
    if (command == CHANGE_ASSIGNMENTS) change_assignments(data, length);
    if (command == GET_ASSIGNMENTS || command == CHANGE_ASSIGNMENTS || command == SELECT_PRESET) send_assignments();
    if (command == GET_VERSION) send_version();
    if (command == BOOTLOADER && length == 4 && memcmp(data, "BOOT", 4) == 0) sys::enterBootloader();
    return true;
}

// Pairs of setting and value. Unknown settings are skipped.
void Editor::change_settings(const uint8_t *data, unsigned length) {
    keyboard::Velocity velocity = settings.get_velocity();
    KeyboardSettings::Split split = settings.get_split();
    LightSettings::Values light = light_settings.get();
    for (unsigned i = 0; i + 2 <= length; i += 2) {
        uint8_t value = data[i + 1];
        switch (data[i]) {
        case CHANNEL: settings.set_channel(value); break;
        case ORGAN_VELOCITY: settings.set_organ_velocity(value); break;
        case MODE: settings.set_mode(value); break;
        case TRANSPOSE: settings.set_transpose(value - ZERO); break;
        case OCTAVE: settings.set_octave(value - ZERO); break;
        case CUSTOM_VELOCITY: velocity.custom = value != 0; break;
        case IN_MIN: velocity.in_min = value / 100.0f; break;
        case IN_MAX: velocity.in_max = value / 100.0f; break;
        case OUT_MIN: velocity.out_min = value / 127.0f; break;
        case OUT_MAX: velocity.out_max = value / 127.0f; break;
        case CENTER_IN: velocity.center_in = value / 100.0f; break;
        case CENTER_OUT: velocity.center_out = value / 100.0f; break;
        case LOWER_BIAS: velocity.lower_bias = value / 100.0f; break;
        case UPPER_BIAS: velocity.upper_bias = value / 100.0f; break;
        case ROTARY_ANIMATION: light.rotary_animation = value != 0; break;
        case BARE_LEDS: light.bare = value / 100.0f; break;
        case BUTTON_LEDS: light.buttons = value / 100.0f; break;
        case SPLIT: split.on = value != 0; break;
        case SPLIT_KEY: split.key = value; break;
        case LOWER_CHANNEL: split.channel = value; break;
        case LOWER_OCTAVE: split.octave = value - ZERO; break;
        case LOWER_MODE: split.mode = value; break;
        case LOWER_ORGAN_VELOCITY: split.organ_velocity = value; break;
        case CONTROL_CHANNEL: assignments.set_control_channel(value); break;
        default: break;
        }
    }
    settings.set_velocity(velocity);
    settings.set_split(split);
    light_settings.set(light);
}

// Groups of control, control change, channel and mode
void Editor::change_assignments(const uint8_t *data, unsigned length) {
    for (unsigned i = 0; i + 4 <= length; i += 4) assignments.set(data[i], {data[i + 1], data[i + 2], data[i + 3]});
}

void Editor::send_version() {
    const uint8_t *number = VERSION.number;
    uint8_t body[] = {HEADER[0], HEADER[1], HEADER[2], VERSION_REPLY, number[0], number[1], number[2]};
    midi.sendSysex(body, sizeof body);
}

void Editor::send_assignments() {
    uint8_t body[4 + 4 * Assignments::COUNT] = {HEADER[0], HEADER[1], HEADER[2], ASSIGNMENTS};
    unsigned length = 4;
    for (int id = 0; id < Assignments::COUNT; id++) {
        const Assignments::Assignment &assignment = assignments.get().controls[id];
        for (uint8_t byte : {(uint8_t)id, assignment.cc, assignment.channel, assignment.mode}) body[length++] = byte;
    }
    midi.sendSysex(body, length);
}

void Editor::send_settings() {
    const keyboard::Velocity &velocity = settings.get_velocity();
    const LightSettings::Values &light = light_settings.get();
    const KeyboardSettings::Split &split = settings.get_split();
    uint8_t body[] = {HEADER[0],
                      HEADER[1],
                      HEADER[2],
                      SETTINGS,
                      CHANNEL,
                      settings.channel(),
                      MODE,
                      (uint8_t)settings.get_mode(),
                      TRANSPOSE,
                      (uint8_t)(settings.get_transpose() + ZERO),
                      OCTAVE,
                      (uint8_t)(settings.get_octave() + ZERO),
                      CUSTOM_VELOCITY,
                      velocity.custom,
                      IN_MIN,
                      to_percent(velocity.in_min),
                      IN_MAX,
                      to_percent(velocity.in_max),
                      OUT_MIN,
                      to_midi(velocity.out_min),
                      OUT_MAX,
                      to_midi(velocity.out_max),
                      CENTER_IN,
                      to_percent(velocity.center_in),
                      CENTER_OUT,
                      to_percent(velocity.center_out),
                      LOWER_BIAS,
                      to_percent(velocity.lower_bias),
                      UPPER_BIAS,
                      to_percent(velocity.upper_bias),
                      ROTARY_ANIMATION,
                      light.rotary_animation,
                      BARE_LEDS,
                      to_percent(light.bare),
                      BUTTON_LEDS,
                      to_percent(light.buttons),
                      CONTROL_CHANNEL,
                      assignments.get().control_channel,
                      SPLIT,
                      split.on,
                      SPLIT_KEY,
                      split.key,
                      LOWER_CHANNEL,
                      split.channel,
                      LOWER_OCTAVE,
                      (uint8_t)(split.octave + ZERO),
                      LOWER_MODE,
                      split.mode,
                      ORGAN_VELOCITY,
                      (uint8_t)settings.get_organ_velocity(),
                      LOWER_ORGAN_VELOCITY,
                      split.organ_velocity,
                      PRESET,
                      (uint8_t)(memory.selected() + 1)};
    midi.sendSysex(body, sizeof body);
}

void Editor::handle_key(const keyboard::Event &event) {
    if (report_keys_ms <= 0 || event.type != keyboard::ON) return;
    uint32_t us = event.travel_us;
    uint8_t body[] = {HEADER[0],
                      HEADER[1],
                      HEADER[2],
                      KEY,
                      event.key,
                      (uint8_t)(us & 0x7F),
                      (uint8_t)(us >> 7 & 0x7F),
                      (uint8_t)(us >> 14 & 0x7F),
                      to_midi(event.velocity)};
    midi.sendSysex(body, sizeof body);
}

// While the velocity is set, it has to be heard in the key mode organ too
void Editor::measure_for(int ms) {
    measure_ms = ms;
    settings.always_measure(ms > 0);
}

void Editor::switch_to(bool new_active) {
    if (new_active == on) return;
    on = new_active;
    if (!on) {
        light_settings.apply();
        return;
    }
    for (Light &light : lights) light = {};
    // Full range, otherwise a dimmed light would seem to be broken
    panel::set_dimming(panel::BARE_LED, 1);
    panel::set_dimming(panel::BUTTON_LED, 1);
}

// Lamp, brightness 0..127, fade time in 20 ms. Several lamps may follow each other.
void Editor::set_lights(const uint8_t *data, unsigned length) {
    for (unsigned i = 0; i + 3 <= length; i += 3) {
        for (const panel::LedField &led : panel::LEDS) {
            if (lamp_number(led) != data[i]) continue;
            Light &light = lights[led.id];
            int fade_ms = data[i + 2] * 20;
            light.target = data[i + 1] / 127.0f;
            light.step_per_ms = fade_ms > 0 ? fabsf(light.target - light.brightness) / fade_ms : 1;
        }
    }
}

void Editor::update(int ms, const panel::State &panel, const PanelFilter &filter) {
    if (report_keys_ms > 0) report_keys_ms -= ms;
    if (measure_ms > 0) measure_for(measure_ms - ms);
    if (!on) return;
    silent_ms += ms;
    if (silent_ms > TIMEOUT_MS) {  // the editor was closed
        switch_to(false);
        return;
    }

    for (Light &light : lights) {
        float rest = light.target - light.brightness, step = light.step_per_ms * ms;
        if (fabsf(rest) <= step) light.brightness = light.target;
        else light.brightness += rest > 0 ? step : -step;
    }

    uint32_t pins = sys::pinLevels();
    seen_high |= pins;
    seen_low |= ~pins;
    report_ms += ms;
    if (report_ms >= REPORT_EVERY_MS) send_report(panel, filter);
}

void Editor::show() const {
    for (int i = 0; i < panel::LED_COUNT; i++) panel::set_led((panel::LedId)i, lights[i].brightness);
}

void Editor::send_report(const panel::State &panel, const PanelFilter &filter) {
    uint8_t report[120] = {HEADER[0], HEADER[1], HEADER[2], RAW};
    unsigned length = 4;
    // MIDI allows only 7 bits per byte. Lowest bits first.
    auto put = [&](uint32_t value, int bytes) {
        for (int i = 0; i < bytes; i++, value >>= 7) report[length++] = value & 0x7F;
    };

    // Everything in the order of the wiring, not of the names
    uint32_t button_bits = 0xFFFF;  // pressed = 0
    for (const panel::ButtonField &button : panel::BUTTONS)
        if (panel.buttons[button.id]) button_bits &= ~(1u << button.bit);
    put(button_bits, 3);

    uint8_t potis[panel::POTI_COUNT] = {};  // which poti is on which channel
    for (const panel::PotiField &poti : panel::POTIS) potis[poti.channel] = poti.id;
    for (uint8_t id : potis) put(panel.potis[id], 2);

    for (int column = 0; column < keyboard::COLUMNS; column++) put(keyboard::raw_contacts(column), 4);
    put(seen_high, 5);
    put(seen_low, 5);

    // The same potis after the filter: exactly, and as the MIDI value
    for (uint8_t id : potis) {
        float value = filter.get_poti(id);
        put((uint32_t)(value * 4095 + 0.5f), 2);
        put((uint32_t)(value * 127 + 0.5f), 1);
    }

    midi.sendSysex(report, length);
    seen_high = seen_low = 0;
    report_ms = 0;
}
