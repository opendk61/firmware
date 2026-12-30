#pragma once
// How the lights look: set by the editor, and remembered when the power is off.
#include "device/panel/types.h"

class LightSettings {
public:
    struct Values {
        bool rotary_animation = true;  // false = the light of the rotary button shows the speed as brightness
        float bare = 1, buttons = 1;   // brightness of the LEDs next to and inside the buttons, 0 to 1
        bool operator==(const Values &) const = default;
    };

    const Values &get() const;
    void set(const Values &new_values);  // ignored if something is out of range

    void apply() const;  // needed when somebody else has changed the dimming

private:
    Values values;
};
