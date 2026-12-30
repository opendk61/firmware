#pragma once
// A button that sends the control change it is assigned to, as toggle, press or click.
// In Crumar's mode it does nothing, then the button has a part of its own.
#include "app/assignments/assignments.h"

class CcButton {
public:
    CcButton(Midi &midi, const Assignments &assignments, Assignments::Id id);

    void press();
    void release();
    void update(int ms);                       // call regularly with the time since the last call
    void receive(const MidiMessage &message);  // the computer has switched it
    bool is_lit() const;                       // switched on, or held

private:
    void send_off();

    Midi &midi;
    const Assignments &assignments;
    Assignments::Id id;
    bool on = false, held = false;
    int pulse_ms = 0;                                            // how long a click still lasts
    uint8_t release_cc = Assignments::OFF, release_channel = 1;  // what still has to be set to 0
};
