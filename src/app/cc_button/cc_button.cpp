#include "cc_button.h"

constexpr int CLICK_MS = 20;  // long enough for programs that only look at the value now and then

CcButton::CcButton(Midi &midi, const Assignments &assignments, Assignments::Id id)
    : midi(midi), assignments(assignments), id(id) {}

void CcButton::press() {
    const Assignments::Assignment &assignment = assignments.get().controls[id];
    if (assignment.mode == Assignments::CRUMAR) return;
    send_off();  // the last click, should it still last
    held = true;
    if (assignment.mode == Assignments::TOGGLE) on = !on;
    assignments.send(id, assignment.mode != Assignments::TOGGLE || on ? 127 : 0);
    if (assignment.mode == Assignments::TOGGLE) return;
    // The assignment may change while the button is held
    release_cc = assignment.cc;
    release_channel = assignments.channel(id);
    pulse_ms = assignment.mode == Assignments::CLICK ? CLICK_MS : 0;
}

void CcButton::release() {
    held = false;
    if (pulse_ms == 0) send_off();  // a click ends by itself
}

void CcButton::update(int ms) {
    if (pulse_ms == 0) return;
    pulse_ms = pulse_ms > ms ? pulse_ms - ms : 0;
    if (pulse_ms == 0) send_off();
}

void CcButton::send_off() {
    if (release_cc != Assignments::OFF) midi.sendCC(release_cc, 0, release_channel);
    release_cc = Assignments::OFF;
    pulse_ms = 0;
}

void CcButton::receive(const MidiMessage &message) {
    if (assignments.matches(id, message)) on = message.data2 >= 64;
}

bool CcButton::is_lit() const { return assignments.get().controls[id].mode == Assignments::TOGGLE ? on : held; }
