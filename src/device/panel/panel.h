#pragma once
// The panel: buttons, potis and LEDs. Reads and writes the hardware, filters nothing.
//
// The hardware is read by device/scan on the other core: every single value is written by one side only, so no
// locks are needed.
#include "types.h"

namespace device::panel {

void init_hardware();

// Brightness 0 to 1. Shown right away.
void set_led(LedId id, float brightness);
// Dims all LEDs of a group, 0 to 1. Multiplied with the brightness of each one.
void set_dimming(LedGroup group, float dimming);

// How the panel is right now
State get_state();

// ---- One step, only for device/scan. The LEDs in the shift register are dimmed by it, so call it as evenly as possible. ----
void start_sync();    // shows the prepared LEDs and reads the buttons
void prepare_leds();  // for the next start_sync()
void finish_sync();
void read_poti();  // every now and then one of them, in turns

}  // namespace device::panel
