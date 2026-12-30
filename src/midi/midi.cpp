#include "midi.h"
#include <string.h>
#include "din/din.h"
#include "usb/usb.h"

void Midi::start(uint8_t txPin) {
    din::start(txPin);
    usb::start();
}

void Midi::update() {
    usb::update();
    din::update();
}

static void send(uint8_t type, uint8_t channel, uint8_t data1, uint8_t data2, unsigned length = 3) {
    uint8_t bytes[3] = {(uint8_t)(type | (channel - 1)), data1, data2};
    usb::write(bytes, length);
    din::write(bytes, length);
}

void Midi::sendNoteOn(uint8_t note, uint8_t velocity, uint8_t channel) {
    send(MidiMessage::NOTE_ON, channel, note, velocity);
}
void Midi::sendNoteOff(uint8_t note, uint8_t velocity, uint8_t channel) {
    send(MidiMessage::NOTE_OFF, channel, note, velocity);
}
void Midi::sendCC(uint8_t cc, uint8_t value, uint8_t channel) { send(MidiMessage::CONTROL_CHANGE, channel, cc, value); }
void Midi::sendProgram(uint8_t program, uint8_t channel) { send(MidiMessage::PROGRAM_CHANGE, channel, program, 0, 2); }

void Midi::sendSysex(const uint8_t *body, unsigned length) {
    uint8_t bytes[192];
    if (length + 2 > sizeof bytes) return;
    bytes[0] = 0xF0;
    memcpy(bytes + 1, body, length);
    bytes[length + 1] = 0xF7;
    usb::write(bytes, length + 2);
}

bool Midi::receive(MidiMessage &m) {
    uint8_t byte;
    while (usb::read(byte))
        if (reader.feed(byte, m)) return true;
    return false;
}
