#include "crumar.h"
#include "device/panel/panel.h"
#include "global/system.h"

using namespace device;

constexpr uint8_t SUSTAIN_CC = 64;

Crumar::Crumar(Midi &midi)
    : midi(midi), assignments(midi), memory(keyboard_settings, light_settings, assignments),
      notes(midi, keyboard_settings), drawbars(assignments),
      vibrato_upper(midi, assignments, Assignments::VIBRATO_UPPER),
      vibrato_lower(midi, assignments, Assignments::VIBRATO_LOWER), perc_on(midi, assignments, Assignments::PERC_ON),
      perc_soft(midi, assignments, Assignments::PERC_SOFT), perc_fast(midi, assignments, Assignments::PERC_FAST),
      perc_third(midi, assignments, Assignments::PERC_THIRD), volume(assignments, Assignments::VOLUME),
      reverb(assignments, Assignments::REVERB), drive(assignments, Assignments::DRIVE),
      swell(assignments, Assignments::SWELL), vibrato_type(assignments), rotary(assignments, light_settings),
      programs(midi), type_button(midi, assignments, Assignments::TYPE),
      rotary_button(midi, assignments, Assignments::ROTARY) {}

void Crumar::start() {
    keyboard_settings.start();
    memory.load();
    light_settings.apply();
    show();
}

void Crumar::update(int ms) {
    rotary.update(ms);
    if (uses_lights) show_rotary();
    memory.update(ms, !notes.is_sounding());
}

void Crumar::handle_key(const keyboard::Event &event) {
    if (!shift) {
        notes.play(event);
        return;
    }
    if (event.type == keyboard::ON) {
        keyboard_settings.press(event.key);
        // Like in the original, this selects the channel of everything. The editor can set them apart.
        assignments.set_control_channel(KeyboardSettings::channel_of(event.key));
        show();
    }
}

void Crumar::handle_panel(const PanelFilter::Event &event) {
    if (event.type == PanelFilter::POTI) {
        move(event.id, event.value);
        return;
    }
    if (event.value == 1) press(event.id);
    else release(event.id);
    show();
}

// With SHIFT they select a preset
void Crumar::press_percussion(int number, CcButton &button) {
    if (shift) memory.select(number);
    else button.press();
}

// Buttons with two parts: in Crumar's mode the CcButton does nothing
void Crumar::press(int button) {
    switch (button) {
    case panel::SHIFT_BTN:
        shift = true;
        notes.end_all();
        notes.send_all_notes_off();
        break;
    case panel::MANUAL_BTN:
        if (shift) sys::enterBootloader();
        drawbars.press();
        break;
    case panel::VIBRATO_BTN: vibrato().press(); break;
    case panel::TYPE_BTN:
        if (assignments.is_crumar(Assignments::TYPE)) vibrato_type.press();
        type_button.press();
        break;
    case panel::PERC_ON_BTN: press_percussion(0, perc_on); break;
    case panel::PERC_SOFT_BTN: press_percussion(1, perc_soft); break;
    case panel::PERC_FAST_BTN: press_percussion(2, perc_fast); break;
    case panel::PERC_THIRD_BTN: press_percussion(3, perc_third); break;
    case panel::ROTARY_SPEED_BTN:
        if (assignments.is_crumar(Assignments::ROTARY)) rotary.press();
        rotary_button.press();
        break;
    case panel::PROG_DOWN_BTN: programs.press_down(shift, assignments.get().control_channel); break;
    case panel::PROG_UP_BTN: programs.press_up(shift, assignments.get().control_channel); break;
    // The pedals get their own part later. This one belongs to the notes, so it uses their channel.
    case panel::SUSTAIN_BTN: midi.sendCC(SUSTAIN_CC, 127, keyboard_settings.channel()); break;
    default: break;
    }
}

void Crumar::release(int button) {
    switch (button) {
    case panel::SHIFT_BTN: shift = false; break;
    case panel::VIBRATO_BTN:  // MANUAL may have been pressed in the meantime
        vibrato_upper.release();
        vibrato_lower.release();
        break;
    case panel::TYPE_BTN: type_button.release(); break;
    case panel::PERC_ON_BTN: perc_on.release(); break;
    case panel::PERC_SOFT_BTN: perc_soft.release(); break;
    case panel::PERC_FAST_BTN: perc_fast.release(); break;
    case panel::PERC_THIRD_BTN: perc_third.release(); break;
    case panel::ROTARY_SPEED_BTN:
        rotary.release();
        rotary_button.release();
        break;
    case panel::SUSTAIN_BTN: midi.sendCC(SUSTAIN_CC, 0, keyboard_settings.channel()); break;
    default: break;
    }
}

void Crumar::move(int poti, float value) {
    switch (poti) {
    case panel::VOLUME: volume.move(value); break;
    case panel::REVERB: reverb.move(value); break;
    case panel::DRIVE: drive.move(value); break;
    case panel::SWELL: swell.move(value); break;
    default: drawbars.move_drawbar(poti - panel::DRAWBAR_1, value); break;
    }
}

void Crumar::receive(const MidiMessage &message) {
    if (message.type != MidiMessage::CONTROL_CHANGE) return;
    for (CcButton *button : cc_buttons) button->receive(message);
    if (assignments.is_crumar(Assignments::ROTARY) && assignments.matches(Assignments::ROTARY, message))
        rotary.receive(message.data2);
    if (assignments.is_crumar(Assignments::TYPE) && assignments.matches(Assignments::TYPE, message))
        vibrato_type.receive(message.data2);
    show();
}

KeyboardSettings &Crumar::get_keyboard_settings() { return keyboard_settings; }

LightSettings &Crumar::get_light_settings() { return light_settings; }

Assignments &Crumar::get_assignments() { return assignments; }

Memory &Crumar::get_memory() { return memory; }

CcButton &Crumar::vibrato() { return drawbars.selected() == Register::UPPER ? vibrato_upper : vibrato_lower; }

void Crumar::use_lights(bool use) {
    if (use == uses_lights) return;
    uses_lights = use;
    show();
}

void Crumar::show() {
    if (!uses_lights) return;
    drawbars.show();
    show_type();
    show_rotary();
    panel::set_led(panel::VIBRATO_LED, vibrato().is_lit() ? 1 : 0);
    show_percussion();
    keyboard_settings.show();
    if (shift) keyboard_settings.show_mode();  // borrows the ring of the TYPE button
}

// While SHIFT is held, the lights of the percussion show the active preset
void Crumar::show_percussion() const {
    const CcButton *buttons[] = {&perc_on, &perc_soft, &perc_fast, &perc_third};  // from left to right
    constexpr panel::LedId LEDS[] = {
        panel::PERC_ON_LED, panel::PERC_SOFT_LED, panel::PERC_FAST_LED, panel::PERC_THIRD_LED};
    static_assert(sizeof(LEDS) / sizeof(*LEDS) == Memory::PRESETS);
    for (int i = 0; i < Memory::PRESETS; i++)
        panel::set_led(LEDS[i], (shift ? i == memory.selected() : buttons[i]->is_lit()) ? 1 : 0);
}

void Crumar::show_type() const {
    if (assignments.is_crumar(Assignments::TYPE)) {
        vibrato_type.show();
        return;
    }
    vibrato_type.hide();
    panel::set_led(panel::TYPE_LED, type_button.is_lit() ? 1 : 0);
}

void Crumar::show_rotary() const {
    if (assignments.is_crumar(Assignments::ROTARY)) rotary.show();
    else panel::set_led(panel::ROTARY_SPEED_LED, rotary_button.is_lit() ? 1 : 0);
}
