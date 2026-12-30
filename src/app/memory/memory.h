#pragma once
// Four presets, each with all settings of the keyboard and the lights and with what the controls send. One of them is
// active: every change belongs to it and is saved by itself, two seconds after the last one. So the presets, and which
// one is active, survive power off.
#include "app/assignments/assignments.h"
#include "app/keyboard_settings/keyboard_settings.h"
#include "app/light_settings/light_settings.h"

class Memory {
public:
    static constexpr int PRESETS = 4;

    Memory(KeyboardSettings &keyboard, LightSettings &lights, Assignments &assignments);

    void load();              // the preset that was active when the power went off
    void select(int preset);  // 0 to 3. Loads it, one that was never used starts with the default settings
    int selected() const;

    // Call regularly with the time since the last call. Saving stops this core for about 50 ms, so it waits
    // until may_save is true.
    void update(int ms, bool may_save);

private:
    // New parts go to the end, then everything that was saved by an older firmware stays valid
    struct Saved {
        KeyboardSettings::Saved keyboard;
        LightSettings::Values lights;
        Assignments::Values assignments;
        alignas(4) uint8_t unused[12];  // stored by a firmware in development
        KeyboardSettings::Split split;
        uint8_t organ_velocity;
        alignas(4) int8_t transpose, octave;  // aligned, so that they do not land in the padding of older firmware
        bool operator==(const Saved &) const = default;
    };
    Saved get_current() const;
    void load_preset();
    void save();

    KeyboardSettings &keyboard;
    LightSettings &lights;
    Assignments &assignments;
    const Saved defaults;
    Saved last;
    uint8_t preset = 0;
    int save_in_ms = -1;  // -1 = nothing to save
};
