#include "vibrato_type.h"
#include "device/panel/panel.h"

using namespace device;

VibratoType::VibratoType(const Assignments &assignments) : assignments(assignments) {}

// The six types are spread over 0 to 127

void VibratoType::press() {
    type = (type + 1) % TYPES;
    assignments.send(Assignments::TYPE, (type * 127 + 2) / (TYPES - 1));
}

void VibratoType::receive(uint8_t value) { type = (value * (TYPES - 1) + 63) / 127; }

void VibratoType::hide() const {
    for (int i = 0; i < TYPES; i++) panel::set_led((panel::LedId)(panel::TYPE_RING_1_LED + i), 0);
}

void VibratoType::show() const {
    panel::set_led(panel::TYPE_LED, 1);
    for (int i = 0; i < TYPES; i++) panel::set_led((panel::LedId)(panel::TYPE_RING_1_LED + i), i == type ? 1 : 0);
}
