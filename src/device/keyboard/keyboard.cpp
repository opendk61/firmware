#include "keyboard.h"
#include "config.h"
#include "logic.h"
#include "velocity.h"
#include "device/shift_register/shift_register.h"
#include "global/queue.h"
#include "pico/stdlib.h"

namespace device::keyboard {

static_assert(COLUMNS * KEYS_PER_COLUMN - FIRST_KEY_POSITION == KEYS);

// Two contacts per key: bits 0..10 are the upper ones, bits 11..21 the lower ones
static const ShiftRegister contacts(CLOCK_PIN, LATCH_PIN, DATA_OUT_PIN, DATA_IN_PIN, 2 * KEYS_PER_COLUMN);

// From the core that reads the hardware to the one that calls update()
struct Change {
    KeyLogic::Change type;
    uint8_t key;
    uint32_t travel_us;
};
static Queue<Change, 256> changes;

static Config config = DEFAULT_CONFIG;
static Event events[64];

// Only used while reading the hardware
static KeyLogic keys[KEYS];
static int open_column = 0, read_column = 0;
static uint32_t switched_at = 0;  // when a column was opened or closed

static volatile uint32_t raw[COLUMNS];

void init_hardware() {
    for (uint8_t pin : COLUMN_PINS) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_OUT);
        gpio_put(pin, 0);
    }
    gpio_put(COLUMN_PINS[open_column], 1);
    switched_at = time_us_32();
}

void load_config(const Config &new_config) { config = new_config; }

uint32_t raw_contacts(int column) { return raw[column]; }

// ---- Reading the hardware ----

static void wait_since_switch(uint32_t us) {
    while (time_us_32() - switched_at <= us) tight_loop_contents();
}

void start_reading() {
    wait_since_switch(COLUMN_ON_US);
    contacts.start();
    read_column = open_column;
}

void close_column() {
    busy_wait_at_least_cycles(ShiftRegister::FREEZE_CYCLES);
    gpio_put(COLUMN_PINS[open_column], 0);
    switched_at = time_us_32();
}

void open_next_column() {
    wait_since_switch(COLUMN_OFF_US);
    open_column = (open_column + 1) % COLUMNS;
    gpio_put(COLUMN_PINS[open_column], 1);
    switched_at = time_us_32();
}

void finish_reading() {
    uint32_t bits = contacts.finish();
    uint32_t now = time_us_32();
    raw[read_column] = bits;
    if (changes.free() < KEYS_PER_COLUMN) return;  // nobody is listening: read it again later instead of losing keys

    for (int row = 0; row < KEYS_PER_COLUMN; row++) {
        int key = read_column + row * COLUMNS - FIRST_KEY_POSITION;
        if (key < 0) continue;
        bool upper = bits >> row & 1;
        bool lower = bits >> (row + KEYS_PER_COLUMN) & 1;
        Mode mode = part_of(key, config).mode;
        if (!upper && keys[key].is_resting(mode)) continue;  // most of them, this saves a lot of time

        KeyLogic::Change change = keys[key].update(upper, lower, now, mode, config);
        if (change != KeyLogic::NONE) changes.push({change, (uint8_t)key, keys[key].travel_us()});
    }
}

// ---- Events ----

static Event to_event(const Change &change) {
    if (change.type == KeyLogic::RELEASED) return {OFF, change.key, 0, 0};
    const Part &part = part_of(change.key, config);
    if (part.mode == ORGAN) return {ON, change.key, part.organ_velocity, 0};
    float velocity = velocity_from_travel(change.travel_us, change.key, config);
    return {ON, change.key, velocity, change.travel_us < config.min_travel_us ? 0 : change.travel_us};
}

std::span<const Event> update() {
    size_t count = 0;
    Change change;
    while (count < std::size(events) && changes.pop(change)) events[count++] = to_event(change);
    return {events, count};
}

}  // namespace device::keyboard
