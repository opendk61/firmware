#pragma once
// The MANUAL button with its three lights, and the nine drawbars. The button selects whether the drawbars
// control the upper manual, the lower manual or the pedals.
#include "app/assignments/assignments.h"

class Register {
public:
    enum Manual { UPPER, LOWER, PEDALS, MANUAL_COUNT };
    static constexpr int DRAWBARS = 9;

    explicit Register(const Assignments &assignments);

    void press();                                 // next manual
    void move_drawbar(int drawbar, float value);  // 0 to 8 from left to right, 0 to 1
    Manual selected() const;
    void show() const;

private:
    const Assignments &assignments;
    Manual manual = UPPER;
    int sent[MANUAL_COUNT][DRAWBARS];  // -1 = nothing yet
};
