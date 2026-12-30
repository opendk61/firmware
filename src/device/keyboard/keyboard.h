#pragma once
// The keys: reads the hardware and reports what has changed.
//
// The hardware is read column by column, by device/scan on the other core.
#include <span>
#include "types.h"

namespace device::keyboard {

void init_hardware();

void load_config(const Config &config);

// Returns the keys pressed or released since the last call, mostly none. Valid until the next call.
std::span<const Event> update();

// The contacts of a column (0 to 7) in the last scan, for debugging: bits 0..10 upper, bits 11..21 lower ones
uint32_t raw_contacts(int column);

// ---- One column, only for device/scan. Call them in this order. ----
void start_reading();     // of the column that is open
void close_column();      // right after start_reading() ...
void open_next_column();  // ... and the next one, which rises until the next start_reading()
void finish_reading();    // what has changed in the column that was read

}  // namespace device::keyboard
