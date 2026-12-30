# OpenDK61 firmware

Custom firmware for the Crumar DK61, a MIDI organ controller with an RP2040.
Unofficial hobby project, not affiliated with Crumar.

The project is built with AI and tested and refined by hand on a real DK61.

| Folder / file             | Content                                   |
|---------------------------|-------------------------------------------|
| `src/`                    | C++20 with the Raspberry Pi Pico SDK      |
| `test/`                   | Tests that run without the device         |
| `docs/protocol.md`        | SysEx protocol spoken with the web editor |
| `release/`                | Built firmware, `open_dk61-<version>.uf2` |

The web editor lives in its own repository, usually checked out next to this one as `../editor`.

> Status: written from scratch, runs on the device.

## Before you install

You can go back to Crumar's current firmware at any time with their updater, see [below](#back-to-the-original). No backup
is needed for that.

Crumar does not give a version number for the firmware, so you cannot look up which one is on your DK61. If you want to
keep exactly that one, back it up first. This needs a terminal and picotool, the tool for Raspberry Pi Pico chips. On a
Mac with [Homebrew](https://brew.sh):

1. Connect the DK61 by USB, **hold SHIFT and press MANUAL**. The drive `RPI-RP2` appears.
2. Save the firmware and restart the DK61:
   ```bash
   brew install picotool
   picotool save -a dk61-original-backup.bin
   picotool reboot
   ```

To restore it, start with step 1 again, then:

```bash
picotool load dk61-original-backup.bin
picotool reboot
```

Keep the backup to yourself: it contains Crumar's firmware.

## Install

1. Connect the DK61 by USB, **hold SHIFT and press MANUAL**. The drive `RPI-RP2` appears.
2. Drag the `.uf2` file from the [latest release](https://github.com/opendk61/firmware/releases) onto the drive. It
   disappears and the DK61 restarts. A warning that the drive was not ejected is normal.

The Install tab of the web editor offers the released versions and can start the bootloader when the custom firmware is
running.
The drive is a normal USB drive, so this should work on Windows and Linux too, but it is only tested on a Mac.
On macOS 13.0 Finder cannot copy the file: update, or use `cp -X open_dk61-<version>.uf2 /Volumes/RPI-RP2/`.

### Back to the original

1. Connect the DK61 by USB, **hold SHIFT and press MANUAL**. The drive `RPI-RP2` appears. If it does not, hold SHIFT while
   plugging in.
2. Only then start Crumar's updater.

If the updater says "device not found", the DK61 is not in the bootloader yet: do step 1, then click RETRY. Your
settings from the original firmware are not touched.

### If nothing works anymore

- **Holding SHIFT while plugging in** starts the bootloader before anything else runs.
- After three crashes in a row it starts by itself.
- The last resort is the BOOT button on the circuit board: hold it while plugging in.

## Shortcuts

All while holding SHIFT. C2 is the lowest key. **Bold** = not in the original firmware.

| Key                     | Function                                                                         |
|-------------------------|----------------------------------------------------------------------------------|
| C2 to Eb3               | MIDI channel 1 to 16, for the notes and the controls                             |
| **B4 / C5 / D5**        | Octave down / reset / up                                                         |
| F5 to G6                | Transpose, C6 = off                                                              |
| B6 / C7 (VEL / NO-VEL)  | Velocity on / off = key mode normal / organ                                      |
| **Percussion ON SOFT FAST THIRD** | Load preset 1 to 4. The light of the active one is on while SHIFT is held |
| PROG – / PROG +         | Program 0 / 127                                                                  |
| MANUAL                  | Bootloader                                                                       |

Pressing SHIFT silences all notes. While it is held, the ring of the TYPE button shows the key mode.

There are four presets. Each holds everything that can be set: channels, key mode, velocity curve, transpose, octave,
split, assignments and the brightness of the lights. Changes always belong to the active preset and are saved after
2 seconds, as soon as no note sounds. A preset that was never used starts with the default settings.

The web editor can split the keyboard once. The lower keys then have a channel, octave and key mode of their own, which
are all saved. It also sets the fixed velocity of the key mode organ. The shortcuts above always change the upper part.

Missing because I don't have the hardware: the rotary pedal and its type (A6 / Bb6).

## Architecture

```
src/
  main.cpp        creates everything and connects it, start reading here
  device/         the hardware without any meaning: keyboard, panel and the chips behind them
  panel_filter/   removes bounce and noise from buttons and potis
  midi/           messages, and the USB and 5-pin ports
  app/            what the device does, one folder per part
    crumar/       connects the parts below with keys, buttons and potis
    editor/       the counterpart of the web editor
  global/         helpers without domain knowledge
```

A folder is what you delete together. `test/run.sh` checks which folder may use which.

Core 1 only runs `device/scan`: every 16 µs it reads one column of keys, writes all LEDs, reads all buttons and now and
then a poti. Nothing else disturbs it, so the keys are measured evenly and the lights do not flicker. The bits of the
shift registers are moved by the PIO. Core 0 does everything else. Only the light of the rotary button has a pin of its
own (GPIO 15), so the PWM hardware dims it.

The whole program is copied to RAM at the start. It goes on running while the settings are saved to the flash.

## Build

```bash
brew install cmake
brew install --cask gcc-arm-embedded
cmake -S . -B build      # downloads the Pico SDK the first time
cmake --build build -j
# Result: build/dk61.uf2
```

### Publish a version

The web editor reads the releases of this repository on GitHub and offers them in its Install tab. Nothing has to be
copied to the editor.

1. Raise the number in `src/global/version.cpp`, build, and copy the result to `release/open_dk61-<version>.uf2`.
2. Commit, then tag the commit with the same number and push both:
   ```bash
   git tag v<version>
   git push origin main v<version>
   ```
3. [Create a release](https://github.com/opendk61/firmware/releases/new) for this tag, attach the `.uf2` file and publish
   it. For a test version, tick "Set as a pre-release".

The editor takes the version from the tag, so it has to look like `v0.1.4` or `v0.2.0-beta`. It leaves out releases
without a `.uf2` file. The newest version is preselected, a pre-release only if there is nothing else.

### Flash without pressing any buttons

```bash
brew install gbevin/tools/sendmidi   # once
cmake --build build --target flash   # builds, starts the bootloader over MIDI and copies the firmware
```

In CLion, choose `flash` as the target and build it. `./flash.sh path/to/file.uf2` copies any other file. This needs
a running custom firmware. Otherwise press SHIFT + MANUAL when the script asks for it.

## Test, format, lint

```bash
test/run.sh             # unit tests and include rules
test/simulator/run.sh   # presses buttons on a simulated device
brew install llvm       # once: clang-format and clang-tidy
./lint.sh               # check only
./lint.sh --fix         # format and fix what can be fixed automatically
```

## How the keys are read

Contacts bounce and can open for a moment while a key is held. The code in `src/device/keyboard` filters that out:

- A contact must be closed in three scans in a row (one scan takes 0.13 ms).
- A key only counts as released when both contacts have been open for 1.5 ms.
- If both contacts close at the same time, a velocity of 80 is used instead of 127.
- A short pause between the columns of the key matrix prevents crosstalk.

## Open

- Check lamp 14 (probably inside the TYPE button) and the order of the six vibrato lamps with the editor's debug view
- USB ID 1209:0001 is a shared test ID for now. An own one from pid.codes will follow in a later version

## License

MIT, see `LICENSE`. Code from others keeps its own license, see `THIRD_PARTY_LICENSES.txt`.
