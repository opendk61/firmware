#pragma once
// What each control sends: control change, MIDI channel, and how a button behaves. Set by the editor, and remembered
// when the power is off.
#include "midi/midi.h"

class Assignments {
public:
    // The order is part of the protocol and of what is saved, so new ones go to the end
    enum Id : uint8_t {
        DRAWBARS_UPPER = 0,  // nine each, from left to right
        DRAWBARS_LOWER = 9,
        DRAWBARS_PEDALS = 18,
        VOLUME = 27,
        REVERB,
        DRIVE,
        PERC_ON,
        PERC_SOFT,
        PERC_FAST,
        PERC_THIRD,
        VIBRATO_UPPER,
        VIBRATO_LOWER,
        ROTARY,
        TYPE,
        // 38 to 40 are free, for the other pedals
        SWELL = 41,
        COUNT
    };

    enum Mode : uint8_t {
        CRUMAR,     // what Crumar made it do. Sliders and knobs only have this one.
        TOGGLE,     // 127, and 0 the next time
        MOMENTARY,  // 127 when pressed, 0 when released
        // Never reuse 3: it was a short pulse, and is read as MOMENTARY
    };

    static constexpr uint8_t OFF = 127;  // as a control change: sends nothing
    static constexpr uint8_t AUTO = 0;   // as a channel: the common one of all controls

    struct Assignment {
        uint8_t cc;       // 0 to 119, or OFF
        uint8_t channel;  // 1 to 16, or AUTO
        uint8_t mode;     // see Mode
        bool operator==(const Assignment &) const = default;
    };

    struct Values {
        uint8_t control_channel;  // 1 to 16
        Assignment controls[COUNT];
        bool operator==(const Values &) const = default;
    };

    explicit Assignments(Midi &midi);

    const Values &get() const;
    // Values out of range are ignored
    void set(int id, Assignment assignment);
    void set_control_channel(int channel);
    void restore(const Values &saved);

    bool is_crumar(Id id) const;
    uint8_t channel(Id id) const;  // 1 to 16
    void send(int id, uint8_t value) const;
    bool matches(Id id, const MidiMessage &message) const;  // is this what the control sends?

private:
    Midi &midi;
    Values values;
};
