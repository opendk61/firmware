#pragma once
// What MIDI looks like. Pure calculation, knows nothing about cables.
#include <stdint.h>

struct MidiMessage {
    enum Type : uint8_t { NOTE_OFF = 0x80, NOTE_ON = 0x90, CONTROL_CHANGE = 0xB0, PROGRAM_CHANGE = 0xC0, SYSEX = 0xF0 };
    uint8_t type;
    uint8_t channel;  // 1..16
    uint8_t data1, data2;
    const uint8_t *body;  // SYSEX only, without F0 and F7
    unsigned length;
};

// Puts messages together from single bytes.
class MidiReader {
public:
    bool feed(uint8_t byte, MidiMessage &out);  // true = message complete

private:
    uint8_t status = 0, data[2], count = 0;
    bool inSysex = false;
    uint8_t buffer[192];
    unsigned length = 0;
};
