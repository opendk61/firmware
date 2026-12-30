#pragma once
// The chip itself: clock, bootloader, watchdog, pins.
#include <stdint.h>

namespace sys {

[[noreturn]] void enterBootloader();

int crashesInARow();              // call once after power on
void startWatchdog(uint32_t ms);  // restarts the chip if it is not fed for so long
void feedWatchdog();

bool nextMillisecond();  // true once per millisecond
uint32_t pinLevels();    // bit n = GPIO n

}  // namespace sys
