#include "note_player.h"

using namespace device;

constexpr int LOWEST_NOTE = 36;       // C2
constexpr uint8_t OFF_VELOCITY = 64;  // MIDI's value for "not measured"
constexpr uint8_t ALL_NOTES_OFF = 123;

NotePlayer::NotePlayer(Midi &midi, const KeyboardSettings &settings) : midi(midi), settings(settings) {}

void NotePlayer::play(const keyboard::Event &event) {
    Note &note = notes[event.key];
    end(note, OFF_VELOCITY);
    if (event.type == keyboard::OFF) return;

    const KeyboardSettings::Part part = settings.part_of(event.key);
    int number = LOWEST_NOTE + event.key + part.semitones;
    if (number < 0 || number > 127) return;

    // Played again while it sounds: end it first, so that every note on has exactly one note off
    if (is_playing(number, part.channel)) midi.sendNoteOff(number, OFF_VELOCITY, part.channel);
    note = {(uint8_t)number, part.channel};
    uint8_t velocity = (uint8_t)(event.velocity * 127 + 0.5f);
    midi.sendNoteOn(note.number, velocity == 0 ? 1 : velocity, note.channel);  // velocity 0 would mean note off
}

void NotePlayer::end_all() {
    for (Note &note : notes) end(note, 0);
}

void NotePlayer::send_all_notes_off() {
    midi.sendCC(ALL_NOTES_OFF, 0, settings.channel());
    const KeyboardSettings::Split &split = settings.get_split();
    if (split.on && split.channel != settings.channel()) midi.sendCC(ALL_NOTES_OFF, 0, split.channel);
}

bool NotePlayer::is_sounding() const {
    for (const Note &note : notes)
        if (note.number != SILENT) return true;
    return false;
}

void NotePlayer::end(Note &note, uint8_t velocity) {
    if (note.number == SILENT) return;
    const Note ended = note;
    note.number = SILENT;
    if (!is_playing(ended.number, ended.channel)) midi.sendNoteOff(ended.number, velocity, ended.channel);
}

bool NotePlayer::is_playing(uint8_t number, uint8_t channel) const {
    for (const Note &note : notes)
        if (note.number == number && note.channel == channel) return true;
    return false;
}
