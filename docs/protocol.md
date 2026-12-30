# SysEx protocol

`F0 7D 44 4B <command> <data…> F7`, over USB only. `7D` is the manufacturer ID for non-commercial use.
Source: `src/app/editor/editor.cpp`.

| Command                                    | Direction | Data                                                   |
|--------------------------------------------|-----------|--------------------------------------------------------|
| `05` Bootloader                            | → DK61    | `42 4F 4F 54` ("BOOT")                                 |
| `07` Debug mode, repeat at least every 5 s | → DK61    | `00` / `01`                                            |
| `08` Set lamps, only in debug mode         | → DK61    | per lamp: number, brightness 0…127, fade time in 20 ms |
| `10` Get settings, answered with `50`      | → DK61    | none                                                   |
| `11` Change settings, answered with `50`   | → DK61    | per setting: number, value                             |
| `12` Get assignments, answered with `52`   | → DK61    | none                                                   |
| `13` Change assignments, answered with `52` | → DK61    | per control: control, CC, channel, mode                |
| `14` Select preset, answered with `50` and `52` | → DK61 | 1…4                                                     |
| `15` Get version, answered with `53`       | → DK61    | none                                                   |
| `16` Measured velocity, repeat at least every 5 s | → DK61 | `00` / `01`, see below                              |
| `47` Raw data, every 40 ms in debug mode   | ← DK61    | see below                                              |
| `50` All settings                          | ← DK61    | per setting: number, value                             |
| `51` Key pressed                           | ← DK61    | see below                                              |
| `52` All assignments                       | ← DK61    | per control: control, CC, channel, mode                |
| `53` Version of the firmware               | ← DK61    | three numbers, `00 01 00` = 0.1.0                      |

`01` to `04`, `06` and `41` to `46` are reserved. They used to transfer the settings.

The version is in `src/global/version.cpp`. Firmware before 0.1.0 does not answer command `15`. In a `.uf2` file the
three numbers come right after the text "DK61 firmware" and a zero, that is how the editor knows the version of a file.

## Settings

Both sides skip numbers they do not know, and the DK61 ignores values out of range. A number is never used again for
something else.

| Number | Setting         | Value                                                                               | Survives power off |
|--------|-----------------|-------------------------------------------------------------------------------------|--------------------|
| 1      | Channel         | 1…16, of the notes                                                                  | yes                |
| 2      | Key mode        | 0 normal, 1 organ. Retired: 2 to 5                                                  | yes                |
| 3      | Transpose       | 64 + semitones, -7…7                                                                | yes                |
| 4      | Octave          | 64 + octaves, -3…3                                                                  | yes                |
| 5      | Custom velocity | 0 = Crumar's curve, 1 = the other velocity values                                   | yes                |
| 6      | In min          | 0…100, slower is as quiet as it gets                                                | yes                |
| 7      | In max          | 0…100, faster is as loud as it gets. Must be more than in min                       | yes                |
| 9      | Out min         | 0…127, the MIDI value                                                               | yes                |
| 10     | Out max         | 0…127, the MIDI value                                                               | yes                |
| 13     | Center in       | 5…95, where the two parts of the curve meet, from in min to in max                  | yes                |
| 14     | Center out      | 0…100, the same from out min to out max                                             | yes                |
| 15     | Lower bias      | 5…95, output halfway through the lower part, 50 = straight, more = louder           | yes                |
| 16     | Upper bias      | 5…95, the same for the upper part                                                   | yes                |
| 17     | Rotary light    | 0 = shows the speed as brightness, 1 = turns along                                  | yes                |
| 18     | Bare LEDs       | 0…100, brightness of the LEDs next to the buttons                                   | yes                |
| 19     | Button LEDs     | 0…100, brightness of the LEDs inside the buttons                                    | yes                |
| 20     | Control channel | 1…16, of all controls without a channel of their own                                | yes                |
| 22     | Split           | 0 / 1. 1 = the lower keys use 24 to 26 and 29 instead of 1, 4, 2 and 28             | yes                |
| 23     | Split key       | 1…60, the lowest key of the upper part                                              | yes                |
| 24     | Lower channel   | 1…16                                                                                | yes                |
| 25     | Lower octave    | 64 + octaves, -3…3                                                                  | yes                |
| 26     | Lower key mode  | like 2                                                                              | yes                |
| 28     | Organ velocity  | 1…127, of all notes in the key mode organ                                           | yes                |
| 29     | Lower organ vel | like 28                                                                             | yes                |
| 30     | Preset          | 1…4, the active one. Is only sent, command `14` changes it                          | yes                |

In is how fast a key goes down, from the time between its two contacts: 0 = 1000 ms, 100 = 1 ms, logarithmic.
Retired: 8 bias of the whole curve, 11 drive, 12 comp, 21 and 27 channels of a second layer.

## Measured velocity

After command `16` with `01`, all keys play with their measured velocity and the velocity curve, also in the key mode
organ. The editor uses this while the curve is on the screen. It is no setting: command `10` still reports the real key
modes, and nothing is saved. It ends with `00`, or by itself 5 s after the last `01`. A note that is held when the way of
playing changes is ended. Firmware before 0.1.4 ignores the command.

## Presets

The DK61 has four presets. Each holds all settings except number 30, and all assignments. Commands `10` to `13` always
belong to the active preset, and changes are saved there by themselves. Command `14` loads another one.

## Assignments

| Control                        | Number                    | Modes      |
|--------------------------------|---------------------------|------------|
| Drawbars upper, lower, pedals  | 0…8, 9…17, 18…26          | 0          |
| Volume, reverb, drive          | 27, 28, 29                | 0          |
| Percussion on, soft, fast, 3rd | 30, 31, 32, 33            | 1, 2, 3    |
| Vib&Cho upper, lower           | 34, 35                    | 1, 2, 3    |
| Rotary, type                   | 36, 37                    | 0, 1, 2, 3 |
| Swell pedal                    | 41                        | 0          |

- 38 to 40 are free and always off.
- CC: 0…119, 127 = sends nothing.
- Channel: 1…16, 0 = the control channel.
- Mode: 0 = as Crumar made it, 1 = toggle (127, then 0), 2 = momentary (127, and 0 when released). Retired: 3, is
  read as 2.

A control with a wrong value is ignored as a whole.

## Keys

For 2 seconds after commands `10` and `11`, the DK61 reports every key that is pressed.

| Bytes | Content                                                                           |
|-------|-----------------------------------------------------------------------------------|
| 1     | key, 0…60 from left to right                                                      |
| 3     | time between the two contacts in µs, 7 bits each, lowest first. 0 = not measured  |
| 1     | velocity, 0…127                                                                   |

## Raw data

Numbers are split into 7-bit pieces, lowest first.

| Bytes  | Content                                                  |
|--------|----------------------------------------------------------|
| 3      | 16 buttons, pressed = 0                                  |
| 13 × 2 | potis, 0…4095                                            |
| 8 × 4  | key contacts per column: bit 0–10 upper, 11–21 lower     |
| 5      | pins that were high at least once since the last report  |
| 5      | pins that were low at least once since the last report   |
| 13 × 3 | potis after the filter: 0…4095 (2), MIDI value 0…127 (1) |

The order of the potis is the one of the multiplexer channels.
