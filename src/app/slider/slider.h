#pragma once
// A slider or knob that sends one control change: volume, reverb, drive and swell.
#include "app/assignments/assignments.h"

class Slider {
public:
    Slider(const Assignments &assignments, Assignments::Id id);

    void move(float value);  // 0 to 1

private:
    const Assignments &assignments;
    Assignments::Id id;
    int sent = -1;  // -1 = nothing yet
};
