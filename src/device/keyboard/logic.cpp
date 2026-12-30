#include "logic.h"
#include "config.h"

namespace device::keyboard {

KeyLogic::Change KeyLogic::update(bool upper, bool lower, uint32_t now, Mode new_mode, const Config &config) {
    if (mode != new_mode) return change_mode(new_mode);

    switch (state) {
    case IDLE:
    case TRAVEL: return press(upper, lower, now, config);

    case DOWN:
        if (!is_released(upper, lower, now, config)) return NONE;
        reset();
        return RELEASED;

    case SILENT:
        if (is_released(upper, lower, now, config)) reset();
        return NONE;
    }
    return NONE;
}

uint32_t KeyLogic::travel_us() const { return travel; }

KeyLogic::Change KeyLogic::change_mode(Mode new_mode) {
    bool was_sounding = state == DOWN;
    mode = new_mode;
    reset();
    state = SILENT;
    return was_sounding ? RELEASED : NONE;
}

KeyLogic::Change KeyLogic::press(bool upper, bool lower, uint32_t now, const Config &config) {
    if (state != TRAVEL) {  // wait until the upper contact is really closed
        if (!upper) {
            upper_seen = lower_seen = 0;
            opening = false;
            return NONE;
        }
        if (upper_seen == 0) upper_at = now;
        upper_seen++;
        count_lower(lower, now);
        if (upper_seen < CONFIRM_SCANS) return NONE;
        state = TRAVEL;
    } else {
        count_lower(lower, now);
    }

    // For the organ the upper contact is enough, otherwise wait for the lower one
    if (mode == ORGAN || lower_seen >= CONFIRM_SCANS) {
        travel = lower_at - upper_at;
        state = DOWN;
        opening = false;
        return PRESSED;
    }

    if (is_released(upper, lower, now, config)) {
        reset();  // only touched
    } else if (lower_seen == 0 && now - upper_at > config.max_travel_us) {
        state = SILENT;  // too slow
    }
    return NONE;
}

void KeyLogic::count_lower(bool lower, uint32_t now) {
    if (!lower) {
        lower_seen = 0;
        return;
    }
    if (lower_seen == 0) lower_at = now;
    if (lower_seen < CONFIRM_SCANS) lower_seen++;
}

bool KeyLogic::is_released(bool upper, bool lower, uint32_t now, const Config &config) {
    if (upper) {
        opening = false;
        return false;
    }
    if (!opening) {
        opening = true;
        open_at = now;
    }
    return now - open_at >= (lower ? config.stuck_us : config.release_us);
}

void KeyLogic::reset() {
    state = IDLE;
    upper_seen = lower_seen = 0;
    opening = false;
}

}  // namespace device::keyboard
