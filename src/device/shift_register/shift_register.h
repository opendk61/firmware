#pragma once
// 74HC165 (in) and 74HC595 (out) on a shared clock and latch.
//
// The PIO moves the bits, so the processor can do something else between start() and finish(), and several
// chains can work at the same time.
#include "pico/stdlib.h"

class ShiftRegister {
public:
    // length = number of bits. The latch pin must be the one after the clock pin.
    ShiftRegister(uint8_t clock_pin, uint8_t latch_pin, uint8_t dataOut_pin, uint8_t dataIn_pin, uint8_t length);

    // Writes all outputs and reads all inputs. Bit n = output n / input n, the two are independent.
    // The inputs are read at the very beginning, FREEZE_CYCLES after start() they may change again.
    void start(uint32_t out = 0) const;
    // Waits until it is done and returns the inputs. Call it once after every start().
    uint32_t finish() const;

    static constexpr uint32_t FREEZE_CYCLES = 64;  // of the processor, about 0.5 us

private:
    uint8_t chips, length, state_machine;
};
