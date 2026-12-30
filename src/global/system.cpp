#include "system.h"
#include "hardware/watchdog.h"
#include "pico/bootrom.h"
#include "pico/stdlib.h"

namespace sys {

constexpr uint32_t TAG = 0xDC610000;  // stored with the counter in a register that survives restarts

void enterBootloader() {
    watchdog_hw->scratch[0] = 0;
    reset_usb_boot(0, 0);
    while (true) tight_loop_contents();
}

int crashesInARow() {
    uint32_t crashes = 0;
    if (watchdog_caused_reboot() && (watchdog_hw->scratch[0] & 0xFFFF0000) == TAG)
        crashes = (watchdog_hw->scratch[0] & 0xFFFF) + 1;
    watchdog_hw->scratch[0] = TAG | crashes;
    return crashes;
}

void startWatchdog(uint32_t ms) { watchdog_enable(ms, true); }

void feedWatchdog() {
    watchdog_update();
    static bool stable = false;
    if (stable || time_us_32() < 10000000) return;
    stable = true;  // 10 seconds without a crash
    watchdog_hw->scratch[0] = TAG;
}

bool nextMillisecond() {
    static uint32_t last = time_us_32();
    uint32_t late = time_us_32() - last;
    if (late < 1000) return false;
    last += late < 100000 ? 1000 : late;  // catch up on small delays, skip big ones
    return true;
}

uint32_t pinLevels() { return gpio_get_all(); }

}  // namespace sys
