#pragma once
// The 5-pin MIDI OUT socket. Moves bytes at 31250 baud.
#include <stdint.h>

namespace din {

void start(uint8_t txPin);
void update();
void write(const uint8_t *bytes, unsigned length);

}  // namespace din
