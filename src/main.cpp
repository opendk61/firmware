// Custom firmware for the Crumar DK61. Creates everything and connects it.
//
// Core 1 only reads and writes the hardware, evenly. Core 0 does everything else.
#include "app/crumar/crumar.h"
#include "app/editor/editor.h"
#include "device/keyboard/keyboard.h"
#include "device/panel/panel.h"
#include "device/scan/scan.h"
#include "global/system.h"
#include "midi/midi.h"
#include "panel_filter/panel_filter.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"

using namespace device;

constexpr uint8_t MIDI_TX_PIN = 0;

static Midi midi;
static PanelFilter panel_filter;
static Crumar crumar(midi);
static Editor editor(midi, crumar.get_keyboard_settings(), crumar.get_light_settings(), crumar.get_assignments(),
                     crumar.get_memory());

// ---- Core 1 ----

[[maybe_unused]] static void run_scan() {
    while (true) scan::update();
}

// ---- Core 0 ----

static void start() {
    // Way out: hold SHIFT while plugging in, or three crashes in a row
    scan::init_hardware();
    if (sys::crashesInARow() >= 3 || panel::get_state().buttons[panel::SHIFT_BTN]) sys::enterBootloader();
    sys::startWatchdog(2000);

    midi.start(MIDI_TX_PIN);
    crumar.start();
#ifndef DK61_SINGLE_CORE
    multicore_launch_core1(run_scan);
#endif
}

static void handle_panel(const PanelFilter::Event &event) {
    // In the debug view every button can be tried out, so SHIFT does nothing there
    bool shift_pressed = event.type == PanelFilter::BUTTON && event.id == panel::SHIFT_BTN && event.value == 1;
    if (editor.active() && shift_pressed) return;
    crumar.handle_panel(event);
}

// While the editor is active, the lights belong to it
static void show_editor() {
    static bool was_active = false;
    if (editor.active()) editor.show();
    else if (was_active) crumar.show();
    was_active = editor.active();
}

// Restarts the device if one of the cores hangs
static void feed_watchdog() {
    static uint32_t last_count = 0;
    uint32_t count = scan::get_count();
    if (count == last_count) return;
    last_count = count;
    sys::feedWatchdog();
}

int main() {
    start();
    while (true) {
#ifdef DK61_SINGLE_CORE  // the simulator only has one core
        for (int i = 0; i < 8; i++) scan::update();
#endif
        for (const keyboard::Event &event : keyboard::update()) {
            crumar.handle_key(event);
            editor.handle_key(event);
        }

        const panel::State state = panel::get_state();
        for (const PanelFilter::Event &event : panel_filter.update(state, time_us_32())) handle_panel(event);

        midi.update();
        MidiMessage message;
        while (midi.receive(message))
            if (!editor.receive(message)) crumar.receive(message);
            else if (!editor.active()) crumar.show();  // it may have changed settings that have a light

        if (sys::nextMillisecond()) {
            crumar.update(1);
            editor.update(1, state, panel_filter);
        }
        show_editor();
        feed_watchdog();
    }
}
