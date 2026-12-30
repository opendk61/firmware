#pragma once
// The DK61 as Crumar built it: a controller for the VB3 organ. Creates all parts and connects them with the
// keys, buttons and potis.
#include "device/keyboard/types.h"
#include "midi/midi.h"
#include "panel_filter/panel_filter.h"
#include "app/assignments/assignments.h"
#include "app/cc_button/cc_button.h"
#include "app/keyboard_settings/keyboard_settings.h"
#include "app/light_settings/light_settings.h"
#include "app/memory/memory.h"
#include "app/note_player/note_player.h"
#include "app/program_buttons/program_buttons.h"
#include "app/register/register.h"
#include "app/rotary_speed/rotary_speed.h"
#include "app/slider/slider.h"
#include "app/vibrato_type/vibrato_type.h"

class Crumar {
public:
    explicit Crumar(Midi &midi);

    void start();
    void handle_key(const device::keyboard::Event &event);
    void handle_panel(const PanelFilter::Event &event);
    void receive(const MidiMessage &message);  // the computer reports what was changed there
    void update(int ms);                       // call regularly with the time since the last call
    void use_lights(bool use);                 // false = they belong to somebody else, it does not touch them
    void show();                               // all lights, only needed when somebody else has changed them

    KeyboardSettings &get_keyboard_settings();
    LightSettings &get_light_settings();
    Assignments &get_assignments();
    Memory &get_memory();

private:
    void press(int button);
    void press_percussion(int number, CcButton &button);  // 0 to 3 from left to right
    void release(int button);
    void move(int poti, float value);
    CcButton &vibrato();  // the one of the selected manual
    void show_percussion() const;
    void show_type() const;
    void show_rotary() const;

    Midi &midi;
    bool shift = false;
    bool uses_lights = true;

    KeyboardSettings keyboard_settings;
    LightSettings light_settings;
    Assignments assignments;
    Memory memory;
    NotePlayer notes;

    Register drawbars;
    CcButton vibrato_upper, vibrato_lower;  // they share a button and a light
    CcButton perc_on, perc_soft, perc_fast, perc_third;
    Slider volume, reverb, drive, swell;

    // These have a mode of their own, and can be assigned like the others instead
    VibratoType vibrato_type;
    RotarySpeed rotary;
    ProgramButtons programs;
    CcButton type_button, rotary_button;

    CcButton *const cc_buttons[8] = {
        &vibrato_upper, &vibrato_lower, &perc_on, &perc_soft, &perc_fast, &perc_third, &type_button, &rotary_button};
};
