#include "register.h"
#include "device/panel/panel.h"

using namespace device;

// In the order of Register::Manual
constexpr Assignments::Id FIRST_DRAWBARS[] = {
    Assignments::DRAWBARS_UPPER, Assignments::DRAWBARS_LOWER, Assignments::DRAWBARS_PEDALS};

Register::Register(const Assignments &assignments) : assignments(assignments) {
    for (auto &drawbars : sent)
        for (int &value : drawbars) value = -1;
}

void Register::press() { manual = (Manual)((manual + 1) % MANUAL_COUNT); }

void Register::move_drawbar(int drawbar, float value) {
    int midi_value = (int)(value * 127 + 0.5f);
    int &last = sent[manual][drawbar];
    if (midi_value == last) return;
    last = midi_value;
    assignments.send(FIRST_DRAWBARS[manual] + drawbar, midi_value);
}

Register::Manual Register::selected() const { return manual; }

void Register::show() const {
    panel::set_led(panel::MANUAL_UPPER_LED, manual == UPPER ? 1 : 0);
    panel::set_led(panel::MANUAL_LOWER_LED, manual == LOWER ? 1 : 0);
    panel::set_led(panel::MANUAL_PEDALS_LED, manual == PEDALS ? 1 : 0);
}
