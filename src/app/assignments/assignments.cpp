#include "assignments.h"

constexpr uint8_t LAST_CC = 119;  // the ones above are commands like "all notes off"

using Assignment = Assignments::Assignment;

// What is printed on the panel
static constexpr Assignments::Values get_defaults() {
    Assignments::Values values = {.control_channel = 1, .controls = {}};
    auto set = [&](int id, uint8_t cc, Assignments::Mode mode = Assignments::CRUMAR) {
        values.controls[id] = {cc, Assignments::AUTO, mode};
    };
    for (int i = 0; i < 9; i++) {
        set(Assignments::DRAWBARS_UPPER + i, 12 + i);
        set(Assignments::DRAWBARS_LOWER + i, 21 + i);
        set(Assignments::DRAWBARS_PEDALS + i, Assignments::OFF);
    }
    set(Assignments::DRAWBARS_PEDALS, 33);
    set(Assignments::DRAWBARS_PEDALS + 1, 35);
    set(Assignments::VOLUME, 7);
    set(Assignments::REVERB, 91);
    set(Assignments::DRIVE, 76);
    set(Assignments::PERC_ON, 66, Assignments::TOGGLE);
    set(Assignments::PERC_SOFT, 70, Assignments::TOGGLE);
    set(Assignments::PERC_FAST, 71, Assignments::TOGGLE);
    set(Assignments::PERC_THIRD, 72, Assignments::TOGGLE);
    set(Assignments::VIBRATO_UPPER, 31, Assignments::TOGGLE);
    set(Assignments::VIBRATO_LOWER, 30, Assignments::TOGGLE);
    set(Assignments::ROTARY, 1);
    set(Assignments::TYPE, 73);
    for (int id = Assignments::TYPE + 1; id < Assignments::SWELL; id++) set(id, Assignments::OFF);
    set(Assignments::SWELL, 11);
    return values;
}

constexpr uint8_t RETIRED_CLICK = 3;  // may still be stored, or come from an older editor

static bool allows(int id, uint8_t mode) {
    if (id >= Assignments::PERC_ON && id <= Assignments::VIBRATO_LOWER)
        return mode >= Assignments::TOGGLE && mode <= Assignments::MOMENTARY;
    if (id == Assignments::ROTARY || id == Assignments::TYPE) return mode <= Assignments::MOMENTARY;
    if (id > Assignments::TYPE && id < Assignments::SWELL) return false;
    return mode == Assignments::CRUMAR;
}

Assignments::Assignments(Midi &midi) : midi(midi), values(get_defaults()) {}

const Assignments::Values &Assignments::get() const { return values; }

void Assignments::set(int id, Assignment assignment) {
    if (assignment.mode == RETIRED_CLICK) assignment.mode = MOMENTARY;
    if (id < 0 || id >= COUNT || !allows(id, assignment.mode)) return;
    if (assignment.channel > 16 || (assignment.cc > LAST_CC && assignment.cc != OFF)) return;
    values.controls[id] = assignment;
}

void Assignments::set_control_channel(int channel) {
    if (channel >= 1 && channel <= 16) values.control_channel = channel;
}

void Assignments::restore(const Values &saved) {
    set_control_channel(saved.control_channel);
    for (int id = 0; id < COUNT; id++) set(id, saved.controls[id]);
}

bool Assignments::is_crumar(Id id) const { return values.controls[id].mode == CRUMAR; }

uint8_t Assignments::channel(Id id) const {
    uint8_t channel = values.controls[id].channel;
    return channel == AUTO ? values.control_channel : channel;
}

void Assignments::send(int id, uint8_t value) const {
    uint8_t cc = values.controls[id].cc;
    if (cc != OFF) midi.sendCC(cc, value, channel((Id)id));
}

bool Assignments::matches(Id id, const MidiMessage &message) const {
    return message.type == MidiMessage::CONTROL_CHANGE && message.data1 == values.controls[id].cc &&
           message.data1 != OFF && message.channel == channel(id);
}
