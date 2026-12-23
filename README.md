# CARMI

Creative Arpeggio MIDI Instrument: a hardware MIDI arpeggiator and chord controller. It sits between a keyboard and a synth, or after a sequencer. It also runs standalone: its own keys play chords, with its own transport and internal clock.

The hardware is a Raspberry Pi Pico 2 with 12 keys in a 4×3 grid, one push encoder, a 320×240 colour LCD, and MIDI in and out (DIN/TRS plus USB).

## What's here

- `firmware/`: a PlatformIO project. The musical engine and the UI are plain C++17 with no hardware code, so they are unit-tested on a computer and shared by the device, a desktop simulator and the plugin.
- `plugin/`: a JUCE plugin (VST3, AU MIDI effect, standalone app). It runs the same engine and the firmware's own screen, so CARMI can be tried in a DAW.
- `docs/`: the feature and UI spec, an interactive mockup of every screen, the display and font plan, the build status, and breadboard bring-up notes.

## Building

From `firmware/`, with PlatformIO:

    pio test -e native                         # unit tests
    pio run -e sim && .pio/build/sim/program   # desktop simulator (brew install sdl2 rtmidi pkg-config)
    pio run -e pico2 -t upload                 # flash a Pico 2

From the repo root, with JUCE 8 or later (`-DCARMI_JUCE_DIR=/path/to/JUCE`):

    cmake -S plugin -B plugin/build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build plugin/build

Details are in `docs/simulator.md`, `docs/plugin.md` and `docs/bringup.md`.

## Current progress

Working on build step 1, the core arpeggiator played from an external keyboard:

- The arp engine is done: nine modes, synced and free rates, range and direction, gate, distance, octave, and note tracking.
- The ARP tab, the desktop simulator (with Mac MIDI in and out) and the plugin all work.
- On the breadboard prototype, the display works. The USB macropad and MIDI through a real synth haven't been confirmed yet.

`docs/STATUS.md` has the detail.

## Plan

1. Finish the arpeggiator: hold, swing, velocity, retrigger, external MIDI clock and USB MIDI.
2. Step editor and velocity page.
3. Chords on CARMI's own keys, and play mode.
4. Chord sequencer, the rest of the chord system, keyboard split, menus, and saving and loading presets.

After that: a custom PCB with hot-swap keys and optional per-key LEDs, and an enclosure.

## How this was made

Designed and directed by me with assistance from Claude Code.
