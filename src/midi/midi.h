#pragma once
// Sends and receives MIDI. Everything goes out over USB and the 5-pin socket at the same time.
#include "message.h"

class Midi {
public:
    void start(uint8_t txPin);
    void update();  // call as often as possible

    // Channels are 1..16
    void sendNoteOn(uint8_t note, uint8_t velocity, uint8_t channel);
    void sendNoteOff(uint8_t note, uint8_t velocity, uint8_t channel);
    void sendCC(uint8_t cc, uint8_t value, uint8_t channel);
    void sendProgram(uint8_t program, uint8_t channel);
    void sendSysex(const uint8_t *body, unsigned length);  // USB only, body without F0 and F7

    bool receive(MidiMessage &m);  // from the computer

private:
    MidiReader reader;
};
