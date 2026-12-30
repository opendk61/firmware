#include "program_buttons.h"

constexpr int FIRST = 0, LAST = 127;

ProgramButtons::ProgramButtons(Midi &midi) : midi(midi) {}

void ProgramButtons::press_down(bool shift, uint8_t channel) { select(shift ? FIRST : program - 1, channel); }

void ProgramButtons::press_up(bool shift, uint8_t channel) { select(shift ? LAST : program + 1, channel); }

void ProgramButtons::select(int new_program, uint8_t channel) {
    program = new_program < FIRST ? FIRST : new_program > LAST ? LAST : new_program;
    midi.sendProgram(program, channel);
}
