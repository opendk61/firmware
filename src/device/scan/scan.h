#pragma once
// Reads and writes all the hardware, in small and always equal steps. Meant for a core of its own, so that
// nothing else can disturb it: the keys are measured evenly and the LEDs do not flicker.
#include <stdint.h>

namespace device::scan {

void init_hardware();

// One step: a column of keys, all LEDs and buttons, now and then a poti. Waits until it is time for it.
void update();

// Goes up with every step. Stands still when the core that calls update() has crashed.
uint32_t get_count();

}  // namespace device::scan
