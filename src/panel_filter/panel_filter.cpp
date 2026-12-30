#include "panel_filter.h"
#include <stdlib.h>
#include "config.h"

using namespace panel_filter;
using namespace device;

std::span<const PanelFilter::Event> PanelFilter::update(const panel::State &state, uint32_t now) {
    event_count = 0;
    for (int id = 0; id < panel::BUTTON_COUNT; id++) update_button(id, state.buttons[id], now);
    for (int id = 0; id < panel::POTI_COUNT; id++) update_poti(id, state.potis[id]);
    started = true;
    return {events, (size_t)event_count};
}

float PanelFilter::get_poti(int id) const { return (float)(potis[id] - POTI_MIN) / (POTI_MAX - POTI_MIN); }

void PanelFilter::update_button(int id, bool contact, uint32_t now) {
    Button &button = buttons[id];
    if (contact == button.pressed) {
        button.changing = false;
        return;
    }
    if (!button.changing) {
        button.changing = true;
        button.changing_since = now;
    }
    if (now - button.changing_since < DEBOUNCE_US) return;

    button.pressed = contact;
    button.changing = false;
    report(BUTTON, id, contact ? 1 : 0);
}

void PanelFilter::update_poti(int id, int raw) {
    int position = raw < POTI_MIN ? POTI_MIN : raw > POTI_MAX ? POTI_MAX : raw;
    if (started) {
        if (position == potis[id]) return;
        bool at_end = position == POTI_MIN || position == POTI_MAX;  // the ends are always reached exactly
        if (!at_end && abs(position - potis[id]) <= POTI_NOISE) return;
    }
    potis[id] = position;
    report(POTI, id, get_poti(id));
}

void PanelFilter::report(Type type, int id, float value) { events[event_count++] = {type, (uint8_t)id, value}; }
