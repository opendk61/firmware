#include "keyboard_settings.h"
#include "device/keyboard/keyboard.h"
#include "device/panel/panel.h"

using namespace device;

// Keys count from 0 = C2, the lowest one
constexpr int LAST_CHANNEL_KEY = 15;  // C2 to Eb3 = channel 1 to 16

constexpr int OCTAVE_DOWN_KEY = 35, OCTAVE_RESET_KEY = 36, OCTAVE_UP_KEY = 38;  // B4 C5 D5
constexpr int MAX_OCTAVE = 3;

constexpr int NO_TRANSPOSE_KEY = 48;  // F5 to G6, C6 = off
constexpr int MAX_TRANSPOSE = 7;

constexpr float MIN_BEND = 0.05f, MAX_BEND = 0.95f;  // the ends would be no curve anymore

constexpr int VELOCITY_ON_KEY = 59, VELOCITY_OFF_KEY = 60;  // B6 C7

void KeyboardSettings::start() { load(); }

void KeyboardSettings::press(int key) {
    set_channel(channel_of(key));

    if (key == OCTAVE_DOWN_KEY) set_octave(octave - 1);
    if (key == OCTAVE_RESET_KEY) set_octave(0);
    if (key == OCTAVE_UP_KEY) set_octave(octave + 1);

    set_transpose(key - NO_TRANSPOSE_KEY);  // all other keys are out of range

    if (key == VELOCITY_ON_KEY) set_mode(keyboard::NORMAL);
    if (key == VELOCITY_OFF_KEY) set_mode(keyboard::ORGAN);
}

// Only a copy is changed, so the key modes stay as they are for the editor and for the memory
void KeyboardSettings::load() const {
    keyboard::Config config = keys;
    if (always_measures) config.upper.mode = config.lower.mode = keyboard::NORMAL;
    keyboard::load_config(config);
}

void KeyboardSettings::always_measure(bool on) {
    if (on == always_measures) return;
    always_measures = on;
    load();
}

int KeyboardSettings::channel_of(int key) { return key <= LAST_CHANNEL_KEY ? key + 1 : 0; }

void KeyboardSettings::set_channel(int new_channel) {
    if (new_channel >= 1 && new_channel <= 16) midi_channel = new_channel;
}

void KeyboardSettings::set_mode(int new_mode) {
    if (new_mode < 0 || new_mode >= keyboard::MODE_COUNT) return;
    keys.upper.mode = (keyboard::Mode)new_mode;
    load();
}

void KeyboardSettings::set_organ_velocity(int new_velocity) {
    if (new_velocity < 1 || new_velocity > 127) return;
    keys.upper.organ_velocity = new_velocity / 127.0f;
    load();
}

void KeyboardSettings::set_velocity(const keyboard::Velocity &velocity) {
    for (float value : {velocity.in_min, velocity.in_max, velocity.center_out, velocity.out_min, velocity.out_max})
        if (!(value >= 0 && value <= 1)) return;
    for (float value : {velocity.center_in, velocity.lower_bias, velocity.upper_bias})
        if (!(value >= MIN_BEND && value <= MAX_BEND)) return;
    if (velocity.in_min >= velocity.in_max) return;
    keys.velocity = velocity;
    load();
}

void KeyboardSettings::set_split(const Split &new_split) {
    if (new_split.key < 1 || new_split.key >= keyboard::KEYS) return;  // each part has at least one key
    if (new_split.channel < 1 || new_split.channel > 16) return;
    if (new_split.octave < -MAX_OCTAVE || new_split.octave > MAX_OCTAVE) return;
    if (new_split.mode >= keyboard::MODE_COUNT) return;
    if (new_split.organ_velocity < 1 || new_split.organ_velocity > 127) return;
    split = new_split;
    keys.lower_keys = split.on ? split.key : 0;
    keys.lower = {(keyboard::Mode)split.mode, split.organ_velocity / 127.0f};
    load();
}

void KeyboardSettings::set_transpose(int new_transpose) {
    if (new_transpose >= -MAX_TRANSPOSE && new_transpose <= MAX_TRANSPOSE) transpose = new_transpose;
}

void KeyboardSettings::set_octave(int new_octave) {
    if (new_octave >= -MAX_OCTAVE && new_octave <= MAX_OCTAVE) octave = new_octave;
}

int KeyboardSettings::get_mode() const { return keys.upper.mode; }

int KeyboardSettings::get_organ_velocity() const { return (int)(keys.upper.organ_velocity * 127 + 0.5f); }

int KeyboardSettings::get_transpose() const { return transpose; }

int KeyboardSettings::get_octave() const { return octave; }

const keyboard::Velocity &KeyboardSettings::get_velocity() const { return keys.velocity; }

const KeyboardSettings::Split &KeyboardSettings::get_split() const { return split; }

uint8_t KeyboardSettings::channel() const { return midi_channel; }

KeyboardSettings::Part KeyboardSettings::part_of(int key) const {
    bool lower = split.on && key < split.key;
    return {lower ? split.channel : midi_channel, transpose + 12 * (lower ? split.octave : octave)};
}

KeyboardSettings::Saved KeyboardSettings::get_saved() const { return {midi_channel, keys.upper.mode, keys.velocity}; }

void KeyboardSettings::restore(const Saved &saved) {
    set_channel(saved.channel);
    set_mode(saved.mode);
    set_velocity(saved.velocity);
}

void KeyboardSettings::show() const { panel::set_led(panel::TRANSPOSE_LED, transpose + 12 * octave != 0 ? 1 : 0); }

void KeyboardSettings::show_mode() const {
    static_assert(keyboard::MODE_COUNT <= 6);  // as many as there are lights in the ring
    for (int i = 0; i < 6; i++)
        panel::set_led((panel::LedId)(panel::TYPE_RING_1_LED + i), i == keys.upper.mode ? 1 : 0);
}
