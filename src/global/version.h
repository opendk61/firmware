#pragma once
#include <stdint.h>

// The name is there so that the version can be found in a .uf2 file, keep it and the order
struct Version {
    char name[14];
    uint8_t number[3];  // each 0 to 127, MIDI allows no more
};

extern const Version VERSION;
