# CARMI firmware

CARMI (Creative Arpeggio MIDI Instrument) is a hardware MIDI arpeggiator and chord controller. It sits between a keyboard and a synth (or after a sequencer), and also runs standalone: in play mode its own keys play chords, with its own transport and internal clock.

This repo turns the design into firmware. The design is settled enough to build from; where the code and the docs disagree, ask before changing behaviour.

## Read first

| File | What it is |
|---|---|
| `docs/STATUS.md` | **Current progress**: what's built, decisions made during implementation, what's next, what's waiting on the user. Keep it up to date. |
| `docs/simulator.md` | Running the desktop simulator: options, MIDI, key map, macropad setup, headless screenshots. |
| `docs/plugin.md` | The JUCE/WebView plugin (VST3, AU MIDI FX, standalone) for testing in a DAW: build, hosts, how it maps the device. |
| `docs/bringup.md` | Breadboard wiring, flashing, the bring-up log, troubleshooting, programming the macropad. |
| `docs/CARMI-spec.md` | The full feature and UI spec (exported from the planning doc). Source of truth for behaviour. |
| `docs/mockup/carmi-mockup.html` | Interactive mockup of every screen. Open it in a browser; keyboard shortcuts are listed on the page. Its JS is working reference logic. |
| `docs/mockup-reference.md` | Map of the mockup's JS functions to firmware modules, plus what the mockup fakes. |
| `docs/display.md` | Screen geometry, colour palette, and the **U8g2 font** plan. |

## Hardware (prototype)

- **MCU:** Raspberry Pi Pico 2 (RP2350), Arduino-Pico core (earlephilhower) under PlatformIO.
- **Keys:** 12 keys in a 4×3 grid plus one push encoder. Prototype on an off-the-shelf 12-key + encoder macropad; custom PCB later (MX 5-pin hot-swap, optional SK6812 mini-E per-key LEDs).
  - Top row: Mode, Hold, Play/Pause, Shift
  - Middle row: Back, Up, OK, Page
  - Bottom row: Left, Down, Right, Menu
  - In play mode the lower 8 keys become chord keys I–VIII (middle row = I–IV, bottom row = V–VIII).
- **Display:** 2.4" 320×240 IPS LCD over SPI (ST7789 or ILI9341). Black background, small fixed-meaning palette, pixel fonts from **U8g2** (see `docs/display.md`).
- **MIDI:** DIN/TRS in and out on a UART (opto-isolated input, 6N138 or H11L1), plus USB MIDI device via Adafruit TinyUSB. Port count is still open (see below).
- **Storage:** LittleFS on the onboard flash.
- Pin assignments live in one header, `firmware/src/pins.h` (breadboard map agreed 2026-11-29; summary in `docs/STATUS.md`). Change pins only with the user's OK. GP2–GP15 are reserved for the custom PCB's keys and encoder.
- Prototype hardware: 2.8" 320×240 SPI TFT (ILI9341 expected), an Arduino-style MIDI shield run at 3.3 V, and a 12-key 2-knob USB macropad on a PIO USB host port (GP26/27). Wiring and bring-up steps: `docs/bringup.md`.

## Architecture

Keep the musical logic free of hardware so it can be unit-tested on the host (and reused later, e.g. in a plugin).

```
firmware/
  platformio.ini        envs: pico2 (device), sim (desktop simulator), native (host tests)
  src/                  main.cpp, pins.h, the glue between the pieces; src/sim/ is the simulator's main
  lib/engine/           pure C++17: arp, step editor, velocity, chords, chord sequencer, split, note tracking, clock maths, preset model
  lib/ui/               screens, navigation, key/encoder handling, drawing through ui::Canvas (no graphics library); talks to the engine only via EngineCommand / EngineSnapshot
  lib/softgfx/          ui::Canvas over a plain RGB565 framebuffer + the U8g2 fonts and role table (no dependencies; used by the plugin)
  lib/gfx/              ui::Canvas over LovyanGFX (device and simulator), using softgfx's fonts
  lib/hal/              device: display, keys/encoder scan, MIDI ports, storage, timers
  lib/hal_sim/          simulator: SDL keys/mouse, CoreMIDI via RtMidi
  test/                 native unit tests for lib/engine, lib/ui and lib/softgfx
plugin/                 JUCE plugin (VST3/AU/standalone): engine + firmware UI in a WebView (docs/plugin.md)
```

- `lib/engine` must not include Arduino headers. It takes events in (note on/off from each source, clock ticks, transport, parameter changes) and emits MIDI events out. Give it a deterministic RNG with a seed so tests are repeatable.
- **Two cores.** MIDI I/O, clock and the engine on one core; UI and display on the other. Arduino-Pico runs `setup()/loop()` on core 0 and `setup1()/loop1()` on core 1, and services TinyUSB from core 0, so the simplest split is engine + MIDI on core 0 and UI on core 1. Confirm this when wiring USB MIDI.
- Cross-core traffic goes through lock-free single-producer/single-consumer queues: UI → engine for parameter edits and key events; engine → UI for a small state snapshot (current step per lane, notes playing, transport, clock source). The UI never blocks the engine.
- **Timing:** drive the engine from a hardware timer at a fixed internal resolution (e.g. 96 PPQN), following 24 PPQN external MIDI clock when present. Free-rate lanes (rate in ms) run on the same timer, independent of tempo.
- **Note tracking:** count holders per (channel, note) across both lanes and Thru zones. Retrigger a sounding note with off-then-on; send the final note-off only when the last holder releases. This is in the spec under "Two arp lanes".
- Pass all non-note MIDI straight through (CCs, pitch bend, mod wheel, program change, sustain to Thru zones).
- **Saving:** one file per preset (32 slots) plus a separate globals file, each with a format version number. Autosave the working state a few seconds after the last change, and only write flash while the transport is stopped or on an explicit save, to avoid timing hiccups.
- Draw each frame into a RAM framebuffer (320×240×16-bit ≈ 150 KB, fine on the RP2350's 520 KB) and push it with DMA; only redraw when state changes or something is animating.

## Libraries (verify current versions and RP2350 support before pinning)

- Arduino-Pico core (earlephilhower) via the maxgerhardt `platform-raspberrypi` PlatformIO platform.
- Adafruit TinyUSB (USB MIDI) and FortySevenEffects Arduino MIDI Library (serial MIDI).
- LittleFS (bundled with the core).
- Display: **LovyanGFX** or **Arduino_GFX**. Both can render U8g2-format fonts directly, which is the reason for choosing one of them. U8g2_for_Adafruit_GFX is the fallback if another driver is used.

## Build order

1. Core arp from an external keyboard: modes, rate, range/direction, gate, distance, octave, hold, swing, velocity, retrigger, internal and external clock, MIDI thru, note tracking. Minimal UI: the ARP tab.
2. Step editor (offset, mute, probability, length/LINK) and the VELO page.
3. Key Chords with the ROOT source for standalone play, plus the play mode screen.
4. Chord sequencer, the rest of the chord system (Key Notes, IN→ROOT / IN ONLY / ASSIGNED sources, chord pool browser, custom chord editor), PATCH tab with keyboard split, second lane unlinking, menu, save/load.

Get step 1 making sound through a real synth before building screens beyond ARP.

## Open questions (don't decide these silently)

- MCU: Pico 2 is the leading choice; a Teensy only if USB host becomes a priority.
- Ports: one MIDI in or two, MIDI thru, DIN or TRS jacks.
- Display: 320×240 IPS LCD is the plan; a 256×128 grayscale OLED (SSD1363) was the alternative.
- Panic in play mode: long-press Back is panic in edit mode, but Back is a chord key in play mode.

## Building and testing

PlatformIO lives in `~/.platformio/penv` (not on PATH). From `firmware/`:

- `~/.platformio/penv/bin/pio test -e native`: engine and UI unit tests (Unity), one folder per suite under `test/`.
- `~/.platformio/penv/bin/pio run -e sim && .pio/build/sim/program`: desktop simulator (needs `brew install sdl2 rtmidi pkg-config`). `--shot f.bmp --keys ... --notes ...` renders a frame headless, useful for checking a screen; `--selftest` checks MIDI end to end. See `docs/simulator.md`.
- `cmake -S plugin -B plugin/build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build plugin/build` (from the repo root): the plugin, installed to `~/Library/Audio/Plug-Ins`. `--target CARMI_Check` builds headless checks of the processor. See `docs/plugin.md`.
- `~/.platformio/penv/bin/pio run -e pico2` (add `-t upload` to flash, `pio device monitor` for the log): device build. The CPU runs at 120 MHz because PIO USB host needs a multiple of 120 MHz.

## Conventions

- C++17, no exceptions or RTTI on the device, no heap allocation in the engine after startup.
- Engine and UI changes come with native tests (`pio test -e native`). `lib/ui` must not include LovyanGFX or Arduino headers; drawing goes through `ui::Canvas`.
- Code is in `namespace carmi` (`carmi::hal`, `carmi::ui`). Headers are included by library folder: `#include "engine/engine.h"`, `"hal/serial_midi.h"`. Refer to the MIDI Library as `::midi::`, since `carmi::midi` (the engine's MIDI constants) shadows it.
- The engine takes time as a `uint64_t` microsecond count (`update(nowUs)`), never reads a clock itself, and queues its output; that keeps it deterministic in tests.
- UI text uses the on-screen labels from the spec exactly (e.g. `IN→ROOT`, `IN ONLY`, `BEAT 1/4`, `STEP END`).
