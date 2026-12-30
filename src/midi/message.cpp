#include "message.h"

bool MidiReader::feed(uint8_t byte, MidiMessage &out) {
    if (byte >= 0xF8) return false;  // clock and the like may appear anywhere
    if (byte == 0xF0) {
        inSysex = true;
        length = 0;
        status = 0;
        return false;
    }
    if (byte == 0xF7) {
        bool complete = inSysex;
        inSysex = false;
        if (complete) out = {MidiMessage::SYSEX, 0, 0, 0, buffer, length};
        return complete;
    }
    if (byte & 0x80) {
        inSysex = false;
        status = byte < 0xF0 ? byte : 0;
        count = 0;
        return false;
    }
    if (inSysex) {
        if (length == sizeof buffer) inSysex = false;  // too long: drop it
        else buffer[length++] = byte;
        return false;
    }
    if (!status) return false;
    data[count++] = byte;
    uint8_t type = status & 0xF0;
    if (count < (type == 0xC0 || type == 0xD0 ? 1 : 2)) return false;
    out = {type, (uint8_t)((status & 0x0F) + 1), data[0], count == 2 ? data[1] : (uint8_t)0, nullptr, 0};
    count = 0;
    return true;
}
