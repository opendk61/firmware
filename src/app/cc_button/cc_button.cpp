#include "cc_button.h"

CcButton::CcButton(Midi &midi, const Assignments &assignments, Assignments::Id id)
    : midi(midi), assignments(assignments), id(id) {}

void CcButton::press() {
    const Assignments::Assignment &assignment = assignments.get().controls[id];
    if (assignment.mode == Assignments::CRUMAR) return;
    held = true;
    if (assignment.mode == Assignments::TOGGLE) on = !on;
    assignments.send(id, assignment.mode != Assignments::TOGGLE || on ? 127 : 0);
    if (assignment.mode == Assignments::TOGGLE) return;
    // The assignment may change while the button is held
    release_cc = assignment.cc;
    release_channel = assignments.channel(id);
}

void CcButton::release() {
    held = false;
    if (release_cc != Assignments::OFF) midi.sendCC(release_cc, 0, release_channel);
    release_cc = Assignments::OFF;
}

void CcButton::receive(const MidiMessage &message) {
    if (assignments.matches(id, message)) on = message.data2 >= 64;
}

bool CcButton::is_lit() const { return assignments.get().controls[id].mode == Assignments::TOGGLE ? on : held; }
