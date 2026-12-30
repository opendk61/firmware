#pragma once
// Turns the two contacts of one key into "pressed" and "released". No hardware, so it can be tested.
//
// A contact can drop out for a moment while the key is held. This must not play the note again. Therefore:
//   - A contact only counts as closed when it was seen in several scans in a row (CONFIRM_SCANS).
//   - It only counts as open when it has been open for a while (release_us).
#include "types.h"

namespace device::keyboard {

class KeyLogic {
public:
    enum Change : uint8_t { NONE, PRESSED, RELEASED };

    // Call once per scan. If the mode changes while the key sounds, it is released and stays silent
    // until the key has been let go.
    Change update(bool upper, bool lower, uint32_t now, Mode new_mode, const Config &config);

    // Nothing to do as long as the upper contact stays open. Then update() can be skipped.
    bool is_resting(Mode current) const { return state == IDLE && upper_seen == 0 && mode == current; }

    // Time between the two contacts, 0 = not measurable. Valid right after PRESSED, but not for ORGAN.
    uint32_t travel_us() const;

private:
    enum State : uint8_t {
        IDLE,    // up
        TRAVEL,  // on the way down
        DOWN,    // sounds
        SILENT,  // does nothing until the key has been released
    };

    Change change_mode(Mode new_mode);
    Change press(bool upper, bool lower, uint32_t now, const Config &config);

    void count_lower(bool lower, uint32_t now);
    bool is_released(bool upper, bool lower, uint32_t now, const Config &config);
    void reset();

    Mode mode = NORMAL;
    State state = IDLE;
    uint8_t upper_seen = 0, lower_seen = 0;            // scans in a row
    uint32_t upper_at = 0, lower_at = 0, open_at = 0;  // when it started
    uint32_t travel = 0;
    bool opening = false;
};

}  // namespace device::keyboard
