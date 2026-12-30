# AGENTS.md

Custom firmware for the Crumar DK61, a MIDI organ controller with an RP2040. C++20, Raspberry Pi Pico SDK.

The web editor is a separate repository, usually checked out next to this one as `../editor`. Both speak the SysEx
protocol in `docs/protocol.md`, which is maintained here.

## Language

- Write code, identifiers, comments, commit messages and documentation in English.

## Purpose

The normal case is Crumar's organ controller. With the default settings the device behaves like the original firmware,
only without its bugs. Everything else (octaves, own velocity curves, a split, other assignments) is a setting.

## Commits

- Small commits, one topic each, imperative subject line in English.
- Do not commit build output. A new `.uf2` in `release/` goes in the same commit as the change it contains.
