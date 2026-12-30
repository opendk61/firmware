#include "memory.h"
#include "global/storage.h"

constexpr int SAVE_AFTER_MS = 2000;

// Blocks of the storage: the presets, and which one is active. Older firmware only had the first block.
constexpr int ACTIVE_PRESET = Memory::PRESETS;
static_assert(ACTIVE_PRESET < storage::BLOCKS);

Memory::Memory(KeyboardSettings &keyboard, LightSettings &lights, Assignments &assignments)
    : keyboard(keyboard), lights(lights), assignments(assignments), defaults(get_current()), last(defaults) {}

Memory::Saved Memory::get_current() const {
    return {keyboard.get_saved(),
            lights.get(),
            assignments.get(),
            {},
            keyboard.get_split(),
            (uint8_t)keyboard.get_organ_velocity(),
            (int8_t)keyboard.get_transpose(),
            (int8_t)keyboard.get_octave()};
}

void Memory::load() {
    uint8_t stored = 0;
    if (storage::load(ACTIVE_PRESET, &stored, sizeof stored) && stored < PRESETS) preset = stored;
    load_preset();
}

void Memory::load_preset() {
    Saved stored = defaults;                 // for what is not stored yet
    stored.assignments.control_channel = 0;  // not stored
    if (!storage::load(preset, &stored, sizeof stored)) stored = defaults;
    keyboard.restore(stored.keyboard);
    lights.set(stored.lights);
    assignments.restore(stored.assignments);
    // Older firmware had one channel for everything
    if (stored.assignments.control_channel == 0) assignments.set_control_channel(keyboard.channel());
    keyboard.set_organ_velocity(stored.organ_velocity);
    keyboard.set_split(stored.split);
    keyboard.set_transpose(stored.transpose);
    keyboard.set_octave(stored.octave);
    last = get_current();
}

void Memory::select(int new_preset) {
    if (new_preset < 0 || new_preset >= PRESETS || new_preset == preset) return;
    if (save_in_ms >= 0 || get_current() != last) save();
    preset = new_preset;
    load_preset();
    save_in_ms = SAVE_AFTER_MS;  // which one is active
}

int Memory::selected() const { return preset; }

void Memory::update(int ms, bool may_save) {
    Saved now = get_current();
    if (now != last) {
        last = now;
        save_in_ms = SAVE_AFTER_MS;
    }
    if (save_in_ms < 0) return;
    save_in_ms = save_in_ms > ms ? save_in_ms - ms : 0;
    if (save_in_ms == 0 && may_save) save();
}

// What has not changed is not written again
void Memory::save() {
    Saved now = get_current();
    storage::save(preset, &now, sizeof now);
    storage::save(ACTIVE_PRESET, &preset, sizeof preset);
    save_in_ms = -1;
}
