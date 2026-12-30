#pragma once
// MIDI channel of the notes, transpose, octave, and the mode and velocity of the keyboard. Set with the keys while
// SHIFT is held, or by the editor. The keys are listed in keyboard_settings.cpp.
//
// The editor can also split the keyboard. Then the lower keys have settings of their own, and all the others apply to
// the upper ones. Transpose and velocity are always for both.
#include "device/keyboard/config.h"
#include <stdint.h>

class KeyboardSettings {
public:
    // The first part of what is remembered when the power is off, see Memory for the rest
    struct Saved {
        uint8_t channel, mode;
        device::keyboard::Velocity velocity;
        bool operator==(const Saved &) const = default;
    };

    // The lower keys, all of this is remembered
    struct Split {
        bool on = false;
        uint8_t key = 24;  // the lowest one of the upper part, C4
        uint8_t channel = 2;
        int8_t octave = 0;
        uint8_t mode = device::keyboard::NORMAL;
        uint8_t organ_velocity = 127;
        bool operator==(const Split &) const = default;
    };

    // What the notes of a key need
    struct Part {
        uint8_t channel;  // 1 to 16
        int semitones;    // transpose and octave together
    };

    void start();                    // loads mode and velocity into the keyboard
    void press(int key);             // a key was pressed while SHIFT is held
    static int channel_of(int key);  // the channel such a key selects, 0 = none

    // Values out of range are ignored
    void set_channel(int new_channel);          // 1 to 16
    void set_mode(int new_mode);                // see device::keyboard::Mode
    void set_organ_velocity(int new_velocity);  // 1 to 127, for the mode ORGAN
    void set_transpose(int new_transpose);      // -7 to 7 semitones
    void set_octave(int new_octave);            // -3 to 3
    void set_velocity(const device::keyboard::Velocity &velocity);
    void set_split(const Split &new_split);

    // true = both parts play with the measured velocity, whatever their mode is. Not remembered, and changes no setting.
    void always_measure(bool on);

    int get_mode() const;
    int get_organ_velocity() const;
    int get_transpose() const;
    int get_octave() const;
    const device::keyboard::Velocity &get_velocity() const;
    const Split &get_split() const;

    uint8_t channel() const;  // 1 to 16
    Part part_of(int key) const;

    Saved get_saved() const;
    void restore(const Saved &saved);  // ignores values that make no sense

    void show() const;       // the light for transpose
    void show_mode() const;  // the mode, on the ring of the TYPE button

private:
    void load() const;  // into the keyboard

    uint8_t midi_channel = 1;
    int transpose = 0;
    int octave = 0;
    Split split;
    device::keyboard::Config keys = device::keyboard::DEFAULT_CONFIG;  // mode and velocity are in there
    bool always_measures = false;
};
