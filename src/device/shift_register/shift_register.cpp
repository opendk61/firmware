#include "shift_register.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "shift_register.pio.h"

// 125 MHz / 3 = 24 ns per cycle, 8 cycles per bit = 5 MHz. More = slower, if the chips or wires cannot keep up.
constexpr uint16_t CLOCK_DIVIDER = 3;

// The program is loaded once, all chains share it
static uint program_offset() {
    static const uint offset = pio_add_program(pio0, &shift_register_program);
    return offset;
}

ShiftRegister::ShiftRegister(uint8_t clock_pin, uint8_t latch_pin, uint8_t dataOut_pin, uint8_t dataIn_pin,
                             uint8_t length)
    // The chips always hold 8 bits: move whole chips, the bits beyond length are dropped later
    : chips((length + 7) / 8), length(length), state_machine(pio_claim_unused_sm(pio0, true)) {
    hard_assert(latch_pin == clock_pin + 1);

    const uint32_t outputs = 1u << clock_pin | 1u << latch_pin | 1u << dataOut_pin;
    pio_sm_set_pins_with_mask(pio0, state_machine, 1u << latch_pin, outputs);
    pio_sm_set_pindirs_with_mask(pio0, state_machine, outputs, outputs | 1u << dataIn_pin);
    pio_gpio_init(pio0, clock_pin);
    pio_gpio_init(pio0, latch_pin);
    pio_gpio_init(pio0, dataOut_pin);
    pio_gpio_init(pio0, dataIn_pin);

    pio_sm_config config = shift_register_program_get_default_config(program_offset());
    sm_config_set_sideset_pins(&config, clock_pin);
    sm_config_set_out_pins(&config, dataOut_pin, 1);
    sm_config_set_in_pins(&config, dataIn_pin);
    sm_config_set_out_shift(&config, true, false, 32);  // lowest bit first
    sm_config_set_in_shift(&config, false, false, 32);  // highest bit first
    sm_config_set_clkdiv_int_frac(&config, CLOCK_DIVIDER, 0);
    pio_sm_init(pio0, state_machine, program_offset(), &config);
    pio_sm_exec(pio0, state_machine, pio_encode_set(pio_y, chips * 8 - 1) | pio_encode_sideset(2, 0b10));
    pio_sm_set_enabled(pio0, state_machine, true);
}

// The PIO needs the chips in reverse order: the last one is filled first
void ShiftRegister::start(uint32_t out) const {
    pio_sm_put(pio0, state_machine, __builtin_bswap32(out) >> (32 - 8 * chips));
}

uint32_t ShiftRegister::finish() const {
    uint32_t in = __builtin_bswap32(pio_sm_get_blocking(pio0, state_machine)) >> (32 - 8 * chips);
    return length >= 32 ? in : in & ((1u << length) - 1);
}
