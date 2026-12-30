#pragma once
// Turns keys into notes. Remembers what every key plays, so that its note is always ended correctly, even if
// channel or transpose have changed in the meantime. If keys of both parts play the same note on the same channel, it
// ends with the last of them.
#include "device/keyboard/types.h"
#include "midi/midi.h"
#include "app/keyboard_settings/keyboard_settings.h"

class NotePlayer {
public:
    NotePlayer(Midi &midi, const KeyboardSettings &settings);

    void play(const device::keyboard::Event &event);
    void end_all();
    void send_all_notes_off();  // also silences what others have started
    bool is_sounding() const;

private:
    static constexpr uint8_t SILENT = 255;

    struct Note {
        uint8_t number = SILENT, channel = 1;
    };

    void end(Note &note, uint8_t velocity);
    bool is_playing(uint8_t number, uint8_t channel) const;

    Midi &midi;
    const KeyboardSettings &settings;
    Note notes[device::keyboard::KEYS];
};
