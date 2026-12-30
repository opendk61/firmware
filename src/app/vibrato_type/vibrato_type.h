#pragma once
// The TYPE button with its ring of lights: steps through vibrato and chorus V1, C1, V2, C2, V3, C3.
#include "app/assignments/assignments.h"

class VibratoType {
public:
    static constexpr int TYPES = 6;

    explicit VibratoType(const Assignments &assignments);

    void press();
    void receive(uint8_t value);
    void show() const;
    void hide() const;  // the ring

private:
    const Assignments &assignments;
    int type = TYPES - 1;  // C3, like the original
};
