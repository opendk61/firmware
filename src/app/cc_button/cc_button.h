#pragma once
// A button that sends the control change it is assigned to, as toggle or momentary.
// In Crumar's mode it does nothing, then the button has a part of its own.
#include "app/assignments/assignments.h"

class CcButton {
public:
    CcButton(Midi &midi, const Assignments &assignments, Assignments::Id id);

    void press();
    void release();
    void receive(const MidiMessage &message);  // the computer has switched it
    bool is_lit() const;                       // switched on, or held

private:
    Midi &midi;
    const Assignments &assignments;
    Assignments::Id id;
    bool on = false, held = false;
    uint8_t release_cc = Assignments::OFF, release_channel = 1;  // what still has to be set to 0
};
