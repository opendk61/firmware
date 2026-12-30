#pragma once
// The USB port. Shows up as a MIDI device and moves bytes.
#include <stdint.h>

namespace usb {

void start();
void update();                                        // call as often as possible
void write(const uint8_t *message, unsigned length);  // one complete message
bool read(uint8_t &byte);

}  // namespace usb
