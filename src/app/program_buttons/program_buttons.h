#pragma once
// PROG - and PROG +: the previous and next program, with SHIFT the first and last one.
#include "midi/midi.h"

class ProgramButtons {
public:
    explicit ProgramButtons(Midi &midi);

    void press_down(bool shift, uint8_t channel);
    void press_up(bool shift, uint8_t channel);

private:
    void select(int new_program, uint8_t channel);

    Midi &midi;
    int program = 0;  // 0 to 127
};
