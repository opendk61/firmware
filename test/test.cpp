// Runs on the computer, without the device: test/run.sh
#undef NDEBUG
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "device/keyboard/config.h"
#include "device/keyboard/logic.h"
#include "device/keyboard/velocity.h"
#include "global/queue.h"
#include "device/panel/types.h"
#include "midi/message.h"
#include "panel_filter/panel_filter.h"

using namespace device;
using keyboard::KeyLogic;

// One key that is moved by hand
struct Key {
    KeyLogic logic;
    keyboard::Config config = keyboard::DEFAULT_CONFIG;
    uint32_t now = 1000;
    std::vector<KeyLogic::Change> changes;
    uint32_t travel = 0;
    bool sounds = false;

    explicit Key(keyboard::Mode mode) {
        config.upper.mode = mode;
        hold(0, 0, 5000);
    }

    void hold(bool upper, bool lower, uint32_t us) {
        for (uint32_t end = now + us; now < end; now += 230) {
            KeyLogic::Change change = logic.update(upper, lower, now, config.upper.mode, config);
            if (change == KeyLogic::NONE) continue;
            changes.push_back(change);
            travel = logic.travel_us();

            // Every note is started and ended exactly once
            bool pressed = change == KeyLogic::PRESSED;
            assert(sounds != pressed);
            sounds = pressed;
        }
    }

    int count(KeyLogic::Change change) const {
        int n = 0;
        for (KeyLogic::Change c : changes) n += c == change;
        return n;
    }
};

static bool is_near(uint32_t us, int expected) { return abs((int)us - expected) < 300; }

static void test_normal() {
    {
        Key key(keyboard::NORMAL);
        key.hold(1, 0, 10000);
        assert(key.changes.empty());
        key.hold(1, 1, 50000);
        assert(key.sounds && is_near(key.travel, 10000));
        key.hold(1, 0, 5000);
        assert(key.sounds);
        key.hold(0, 0, 5000);
        assert(key.changes.size() == 2 && !key.sounds);
    }
    {  // contacts drop out while the key is held
        Key key(keyboard::NORMAL);
        key.hold(1, 0, 8000);
        key.hold(1, 1, 20000);
        for (int i = 0; i < 40; i++) {
            key.hold(0, i % 2, 230 + i * 25);
            key.hold(1, 1, 3000);
        }
        assert(key.changes.size() == 1);
    }
    {  // ghost in a single scan
        Key key(keyboard::NORMAL);
        key.hold(1, 1, 230);
        key.hold(0, 0, 5000);
        assert(key.changes.empty());
    }
    {  // both contacts at once: not measurable
        Key key(keyboard::NORMAL);
        key.hold(1, 1, 5000);
        assert(key.count(KeyLogic::PRESSED) == 1 && key.travel < key.config.min_travel_us);
    }
    {  // too slow: silent until it was released
        Key key(keyboard::NORMAL);
        key.hold(1, 0, 1100000);
        key.hold(1, 1, 20000);
        assert(key.changes.empty());
        key.hold(0, 0, 5000);
        key.hold(1, 0, 5000);
        key.hold(1, 1, 5000);
        assert(key.sounds);
    }
}

static void test_organ() {
    {
        Key key(keyboard::ORGAN);
        key.hold(1, 0, 1000);
        assert(key.sounds);
        key.hold(0, 0, 5000);
        assert(!key.sounds);
    }
}

// Whatever happens, a key that has been let go is silent. Key checks that no note starts or ends twice.
static void test_nothing_hangs() {
    srand(1);
    for (int round = 0; round < 700; round++) {
        Key key((keyboard::Mode)(round % keyboard::MODE_COUNT));
        bool switch_modes = round % 7 == 0;
        for (int i = 0; i < 300; i++) {
            if (switch_modes && rand() % 10 == 0) key.config.upper.mode = (keyboard::Mode)(rand() % keyboard::MODE_COUNT);
            int contacts = rand() % 4;
            key.hold(contacts & 1, contacts >> 1, 230 * (1 + rand() % 40));
        }
        key.hold(0, 0, 5000);
        assert(!key.sounds);

        key.hold(1, 1, 5000);
        key.hold(0, 1, 50000);  // the lower contact hangs
        assert(!key.sounds);
    }
}

static void test_queue() {
    Queue<int, 4> queue;
    int value = 0, next = 0;
    assert(queue.free() == 4 && !queue.pop(value));
    for (int i = 0; i < 100; i++) {  // around the end many times, with two in it
        queue.push(i);
        if (i > 0) assert(queue.pop(value) && value == next++);
    }
    assert(queue.free() == 3);
}

static void test_velocity() {
    keyboard::Config config = keyboard::DEFAULT_CONFIG;
    // MIDI value for a travel time in ms, on a white key by default
    auto midi = [&](float ms, int key = 0) {
        return (int)(keyboard::velocity_from_travel((uint32_t)(ms * 1000), key, config) * 127 + 0.5f);
    };

    // Crumar's curve: loud, steep, then flat. Black keys have a shorter way.
    assert(midi(1) > 120 && midi(50) > 30 && midi(50) < 35 && midi(300) == 0);
    assert(midi(30, 1) < midi(30, 0));
    assert(midi(0) == 80);  // not measurable

    // The editor draws the same curve, see editor/src/lib/velocity.test.ts
    config.velocity = {.custom = true,
                       .in_min = 0.33f,
                       .in_max = 0.9f,
                       .center_in = 0.5f,
                       .center_out = 0.5f,
                       .lower_bias = 0.5f,
                       .upper_bias = 0.5f,
                       .out_min = 0,
                       .out_max = 1};
    assert(midi(1) == 127 && midi(2) == 127 && midi(10) == 75 && midi(100) == 1 && midi(500) == 0);
    config.velocity = {.custom = true,
                       .in_min = 0.2f,
                       .in_max = 0.8f,
                       .center_in = 0.6f,
                       .center_out = 0.4f,
                       .lower_bias = 0.8f,
                       .upper_bias = 0.25f,
                       .out_min = 0.2f,
                       .out_max = 0.8f};
    assert(midi(2) == 102 && midi(10) == 66 && midi(50) == 52 && midi(400) == 25);

    // It goes exactly through the center, and through the bias halfway to it. 31.62 ms is in = 0.5.
    config.velocity = {.custom = true,
                       .in_min = 0,
                       .in_max = 1,
                       .center_in = 0.5f,
                       .center_out = 0.3f,
                       .lower_bias = 0.9f,
                       .upper_bias = 0.2f,
                       .out_min = 0,
                       .out_max = 1};
    auto is_near = [&](float ms, float expected) {
        return fabsf(keyboard::velocity_from_travel((uint32_t)(ms * 1000), 0, config) - expected) < 0.01f;
    };
    assert(is_near(31.62f, 0.3f) && is_near(177.8f, 0.3f * 0.9f) && is_near(5.623f, 0.3f + 0.7f * 0.2f));

    // Longer never gets louder, and it stays between min and max
    config.velocity.out_min = 0.2f;
    config.velocity.out_max = 0.8f;
    for (float center : {0.05f, 0.5f, 0.95f}) {
        for (float lower : {0.05f, 0.5f, 0.95f}) {
            for (float upper : {0.05f, 0.5f, 0.95f}) {
                config.velocity.center_in = center;
                config.velocity.center_out = 1 - center;
                config.velocity.lower_bias = lower;
                config.velocity.upper_bias = upper;
                for (int ms = 1, last = 127; ms < 1000; ms++) {
                    int now = midi(ms);
                    assert(now <= last && now >= 25 && now <= 102);
                    last = now;
                }
            }
        }
    }
}

static void test_panel_filter() {
    PanelFilter filter;
    panel::State state = {};
    uint32_t now = 0;
    std::vector<PanelFilter::Event> events;
    auto wait = [&](int ms) {
        events.clear();
        for (int i = 0; i < ms * 4; i++, now += 250, state.poti_round = now / 1750)
            for (const PanelFilter::Event &event : filter.update(state, now)) events.push_back(event);
    };

    state.potis[panel::VOLUME] = 2000;
    wait(1);
    assert(events.size() == panel::POTI_COUNT);  // every poti reports its position once

    state.potis[panel::VOLUME] = 2015;  // noise
    wait(20);
    assert(events.empty());
    for (int raw : {4085, 12}) {  // both ends are reached exactly
        state.potis[panel::VOLUME] = raw;
        wait(20);
        assert(!events.empty() && events.back().type == PanelFilter::POTI && events.back().id == panel::VOLUME);
        assert(events.back().value == (raw > 2000 ? 1 : 0));
    }

    // Nobody moves it: noise around any position, and now and then a wrong measurement
    srand(1);
    auto noisy = [&](int position) {
        events.clear();
        state.potis[panel::VOLUME] = position + rand() % 31 - 15;
        if (rand() % 100 == 0) state.potis[panel::VOLUME] = rand() % 4096;
        state.poti_round++;
        for (const PanelFilter::Event &event : filter.update(state, now)) events.push_back(event);
        return events.size();
    };
    int unwanted = 0;
    for (int position = 100; position < 4000; position += 100) {
        for (int i = 0; i < 700; i++) noisy(position);  // until it has settled
        for (int i = 0; i < 1000; i++) unwanted += noisy(position);
    }
    assert(unwanted <= 3);  // in about a minute. Without the average there are thousands.

    // Turned slowly, in 14 s from one end to the other: no MIDI value is left out
    int last = 0, largest = 0;
    for (int i = 0; i < 50; i++) state.potis[panel::VOLUME] = 0, state.poti_round++, filter.update(state, now);
    for (int raw = 0; raw < 4096 * 2; raw++) {
        state.potis[panel::VOLUME] = raw / 2;
        state.poti_round++;
        filter.update(state, now);
        int midi = (int)(filter.get_poti(panel::VOLUME) * 127 + 0.5f);
        largest = std::max(largest, midi - last);
        assert(midi >= last);
        last = midi;
    }
    assert(last == 127 && largest == 1);

    state.buttons[panel::SHIFT_BTN] = true;
    wait(5);
    state.buttons[panel::SHIFT_BTN] = false;
    wait(20);
    assert(events.empty());  // too short
    for (bool pressed : {true, false}) {
        state.buttons[panel::SHIFT_BTN] = pressed;
        wait(20);
        assert(events.size() == 1 && events[0].type == PanelFilter::BUTTON && events[0].id == panel::SHIFT_BTN);
        assert(events[0].value == (pressed ? 1 : 0));
    }
}

static void test_midi_reader() {
    MidiReader reader;
    MidiMessage message;
    int found = 0;
    auto feed = [&](const std::vector<uint8_t> &bytes) {
        found = 0;
        for (uint8_t byte : bytes) found += reader.feed(byte, message);
    };
    feed({0xBF, 0xF8, 7, 100});  // clock in between
    assert(found == 1 && message.type == MidiMessage::CONTROL_CHANGE && message.channel == 16);
    assert(message.data1 == 7 && message.data2 == 100);
    feed({8, 1, 9, 2});  // running status
    assert(found == 2 && message.data1 == 9 && message.data2 == 2);
    feed({0xF0, 0x7D, 1, 0xF8, 2, 0xF7});
    assert(found == 1 && message.type == MidiMessage::SYSEX && message.length == 3 && message.body[2] == 2);
    feed({0xF0, 1, 0x90, 60, 100});  // aborted SysEx
    assert(found == 1 && message.type == MidiMessage::NOTE_ON);
    std::vector<uint8_t> too_long(300, 1);
    too_long[0] = 0xF0;
    too_long.back() = 0xF7;
    feed(too_long);
    assert(found == 0);
}

int main() {
    test_normal();
    test_organ();
    test_nothing_hangs();
    test_queue();
    test_velocity();
    test_panel_filter();
    test_midi_reader();
    puts("All tests passed.");
}
