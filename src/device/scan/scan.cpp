#include "scan.h"
#include "config.h"
#include "device/keyboard/keyboard.h"
#include "device/panel/panel.h"
#include "pico/stdlib.h"

namespace device::scan {

static uint32_t next_step_at = 0;
static volatile uint32_t count = 0;

void init_hardware() {
    keyboard::init_hardware();
    panel::init_hardware();
}

static void wait_for_next_step() {
    while ((int32_t)(time_us_32() - next_step_at) < 0) tight_loop_contents();
    next_step_at += STEP_US;
    if ((int32_t)(time_us_32() - next_step_at) >= 0) next_step_at = time_us_32();  // too late: do not catch up
}

// While the PIO moves the bits and the columns settle, the processor does the next part.
void update() {
    wait_for_next_step();

    keyboard::start_reading();
    panel::start_sync();

    keyboard::close_column();
    panel::prepare_leds();
    keyboard::open_next_column();

    panel::finish_sync();
    keyboard::finish_reading();
    panel::read_poti();

    count = count + 1;
}

uint32_t get_count() { return count; }

}  // namespace device::scan
