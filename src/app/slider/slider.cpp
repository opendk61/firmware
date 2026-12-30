#include "slider.h"

Slider::Slider(const Assignments &assignments, Assignments::Id id) : assignments(assignments), id(id) {}

void Slider::move(float value) {
    int midi_value = (int)(value * 127 + 0.5f);
    if (midi_value == sent) return;  // moved, but not by a whole MIDI step
    sent = midi_value;
    assignments.send(id, midi_value);
}
