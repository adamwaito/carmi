# Project status

Last updated: 2026-12-22 (JUCE/WebView plugin for testing in a DAW; hardware bring-up paused at the USB host). Update this file when a piece of work lands or a decision is made.

## Where things are

**Build step 1 (core arp from an external keyboard), in progress.** The engine and the ARP tab run in a desktop simulator on the Mac (`docs/simulator.md`), with real MIDI in and out. The Pico 2, display, MIDI shield and macropad have arrived; The breadboard is wired and flashed (`docs/bringup.md`): the ARP tab shows on the LCD and keys typed in the serial monitor drive it. The macropad isn't detected yet: the USB-A breakout's socket shorts D+ to D− when a plug is in; swap to the second breakout next. MIDI through a real synth is still untested. **Full troubleshooting state: the bring-up log at the end of `docs/bringup.md`.**

| Area | State |
|---|---|
| Firmware scaffold (`lib/engine`, `lib/ui`, `lib/gfx`, `lib/hal`, `lib/hal_sim`; `pico2`, `sim`, `native` envs) | Done |
| Arp engine (modes, rate, range/direction, gate, distance, octave) | Done, 57 native tests passing |
| UI ↔ engine link (`EngineCommand` / `EngineSnapshot` over SPSC queues) | Done, tested |
| ARP tab (`lib/ui`), drawn with LovyanGFX + U8g2 fonts (`lib/gfx`) | Done in the simulator, 15 native tests; not yet on the device |
| Desktop simulator (SDL window, keyboard/macropad, CoreMIDI) | Done; `--selftest` passes (chord in, arp out at 125 ms per 1/16) |
| `firmware/src/pins.h` | Written (pin map agreed 2026-11-29) |
| Pico 2 firmware: MIDI + engine on core 0; USB host keys + UI + LCD on core 1 | Written, compiles (RAM 47 KB, flash 159 KB); **not yet run on hardware** |
| Display driver (LovyanGFX, ILI9341 or ST7789, SPI0 + DMA, PWM backlight) | Working on the breadboard (ARP tab draws). The ID read returns `ffffffff` (SDO may not be driven by the module); SPI write is 10 MHz for now |
| Macropad via PIO USB host (GP26/27) | Written; HID decoder unit-tested; not yet run |
| Key/encoder scanning for the custom PCB | Not started (GP2–GP15 reserved) |
| Plugin (`plugin/`: VST3, AU MIDI FX, standalone; firmware screen in a WebView) | Done, builds and installs; `auval` passes; 10 headless checks pass (`CARMI_Check`). Not yet tried in REAPER/Logic by the user. See `docs/plugin.md` |
| `lib/softgfx` (framebuffer canvas + U8g2 decoder) | Done; pixel-identical to LovyanGFX; 9 native tests |

## Done

### Engine (`firmware/lib/engine/src/engine/`)

| File | What it does |
|---|---|
| `midi.h` | `MidiMsg` (channels 0–15 internally), `MidiSink` output interface |
| `ring_buffer.h` | Lock-free SPSC queue (for the engine's output now, cross-core traffic later) |
| `rng.h` | Seeded xorshift32; RANDOM mode reseeds from the lane's Seed at each pattern restart, so a seed gives a repeatable pattern |
| `scales.h/.cpp` | Keys, scales (MAJOR, MINOR, DORIAN, MIXOLYD) and `shiftByDegrees` for Distance SCALE |
| `params.h/.cpp` | `LaneParams`, enums with the spec's on-screen labels, limits, `clamp()` |
| `arp_modes.h/.cpp` | `buildPool` (Octave → Range/Direction → Distance) and `buildSequence` (the mode ordering) |
| `tempo_clock.h/.cpp` | 96 PPQN internal clock; integer tick maths (no drift), tempo changes re-anchor on the last tick |
| `note_tracker.h/.cpp` | Holder counts per (channel, note): retrigger as off-then-on, final off only when the last holder lets go |
| `arp_lane.h/.cpp` | One lane: held notes (played order), step position, gates (%, FIXED, LEGATO), SYNC and FREE rates |
| `engine.h/.cpp` | Top level: `midiIn(msg, nowUs)`, `update(nowUs)`, `popOutput()`, transport, tempo, panic, input channel, pass-through |

Modes: UP, DOWN, UP DOWN, CONVERGE, DIVERGE, PINKY UP, THUMB UP, PLAYED, RANDOM (ported from the mockup's `pool()`/`sequence()`).

### UI (`firmware/lib/ui/src/ui/`)

Hardware-free, like the engine: it draws through a small `Canvas` interface and talks to the engine only through `EngineCommand` (edits, transport) and `EngineSnapshot` (held notes, position, tick, transport). It keeps its own copy of the editable settings and sends the whole `LaneParams` on each edit.

| File | What it does |
|---|---|
| `canvas.h`, `palette.h`, `draw.h/.cpp` | Drawing interface, the display.md palette, text with ▲▼◀▶▸ drawn as triangles (U8g2 Latin-1 fonts don't have them) |
| `input.h` | The 12 keys and encoder events |
| `arp_rows.h/.cpp` | ARP rows: label, value text, Shift secondary, editing (the mockup's `P` table) |
| `app.h/.cpp` | Key handling (Shift hold/latch, lane switch, transport, tabs, long-press Back = panic, encoder click = OK, press-and-turn = coarse) and drawing: header, tab row, ARP list, preview, hint bar, toasts |

The layout is the mockup's 2× DOM layout halved to device pixels. The preview runs the engine's own `buildSequence` on the snapshot's held notes (or the I chord in the key, labelled PREVIEW, when nothing is held).

### Graphics and simulator

- `lib/gfx`: `LgfxCanvas` (Canvas over a LovyanGFX sprite), shared by the device and the simulator.
- `lib/softgfx`: the U8g2 fonts (`u8g2_fonts.c`, 53 KB, with u8g2's license file), the role → font table (`fonts.cpp`, used by `lib/gfx` too), and `FbCanvas`, a dependency-free canvas over a RAM framebuffer used by the plugin.
- `plugin/`: JUCE 9 plugin. The engine runs on the audio thread on sample time (updated every 16 samples), and `ui::App` runs on the message thread. It follows the host tempo and restarts the pattern on host play. Lane settings are saved with the host project. See `docs/plugin.md`.
- `lib/hal_sim` + `src/sim/main.cpp`: SDL window via LovyanGFX's `Panel_sdl`, keyboard/macropad/mouse-wheel mapping, RtMidi (virtual ports "CARMI In"/"CARMI Out" plus optional real ports). Engine thread and UI thread joined by the same SPSC queues the Pico's two cores will use. `--shot` renders a frame headless (BMP); `--selftest` checks MIDI end to end.

### Device (`firmware/src/`, `firmware/lib/hal/`)

Hardware (breadboard prototype): Pico 2; 2.8" 240×320 SPI TFT "V1.2" (ILI9341 expected, no touch); Arduino-Uno-style MIDI shield (6N138, IN/OUT/THRU) run at 3.3 V; 12-key 2-knob CH55x-type macropad on a USB-A breakout. Wiring and checks: `docs/bringup.md`.

| Pin | Use |
|---|---|
| GP0 / GP1 | MIDI TX / RX (UART0, `Serial1`) |
| GP16–GP22 | LCD on SPI0: MISO, CS, SCK, MOSI, DC, RESET, backlight (PWM) |
| GP26 / GP27 | USB host D+ / D− (PIO USB) |
| GP2–GP15 | Reserved for the custom PCB's keys and encoder |
| VBUS | LCD VCC and macropad power; 3V3 OUT powers the MIDI shield |

- `src/main.cpp`: core 0 runs MIDI in → engine → MIDI out and prints the log to USB serial; core 1 runs the USB host, `ui::App`, and draws into a 320×240 sprite pushed to the LCD (≤30 fps while animating). The cores share only SPSC queues, the same as the simulator. The internal clock starts at power-up.
- `hal/serial_midi`: FortySevenEffects MIDI Library on a `SerialUART`. `hal/timebase.h`: `time_us_64()`.
- `hal/display`: LovyanGFX device for ILI9341 or ST7789 (`LCD_IS_ST7789` in `pins.h`), 40 MHz SPI write, reads the controller ID (0x04, 0xD3) for the log.
- `hal/usb_host_keys`: Adafruit TinyUSB host over Pico-PIO-USB (0.7.3); boot-keyboard reports go through `ui::HidKeyboardDecoder` (`lib/ui/src/ui/hid_keys.*`, 5 native tests). Logs mounts and every raw report for bring-up.
- The USB serial console from step 1 has been removed; the ARP tab replaces it.
- **Serial keys** (stopgap until the macropad's USB host port is wired, kept for testing): characters typed in `pio device monitor` drive the UI. `ui::SerialKeyDecoder` (lib/ui, tested in `test_serial_keys`) turns them into taps on core 0; a queue carries them to core 1 alongside the macropad's events. Key list in `docs/bringup.md`.

### Tooling

- PlatformIO 6.2.0 installed in `~/.platformio/penv` (where the VS Code extension expects it). SDL2, RtMidi and pkg-config from Homebrew for the simulator.
- The `pico2` build has compiled successfully against a stand-in `pins.h` (RAM 22 KB / 512 KB, flash 95 KB). To repeat that without writing `pins.h`, put a stand-in in another directory and run
  `PLATFORMIO_BUILD_FLAGS="-I/path/to/dir" ~/.platformio/penv/bin/pio run -e pico2`.

## Decisions made along the way

- **Breadboard bring-up (2026-12-05):** the first white screen was a wiring error, since corrected. LCD SPI write speed lowered from 40 to 10 MHz for jumper wires (`lib/hal/src/hal/display.cpp`); try raising it once everything's stable. Type `?` in the serial monitor to reprint the startup log and the USB host line state. USB host pull-downs are 5 kΩ (8.2 kΩ or less for RP2350 erratum E9). The macropad hasn't mounted yet because of a faulty breakout socket; see the bring-up log in `docs/bringup.md`. The shield's RX line idles at 2.75 V (fine; the 6N138 runs below its 4.5 V rating, so suspect it first if MIDI IN is flaky).

Choices made during implementation that the spec didn't settle. Change them if they're wrong.

- **Lane defaults:** lane A source INPUT on channel 1; lane B OFF on channel 2. The spec's defaults (both lanes on CHORDS, B linked to A) wait for the chord engine (step 3) and lane linking (step 4). A CHORDS lane is currently silent.
- **No lane listening → notes pass through**, still via the note tracker.
- **Velocity is "as played"** (the held note's velocity) until the velocity modes exist.
- **Grid start:** on a SYNC lane, the first note after silence waits for the next step boundary and the pattern restarts from the top. A FREE lane starts on the first note. Adding a note to a held chord keeps the position.
- **Distance SCALE** leaves held notes unchanged (offset 0); only the repeats are snapped into key. The mockup's sketch also snapped the held notes.
- **Range BOTH with an even range** leans up (range 4 = −1, 0, +1, +2), as in the mockup.
- **Out-of-range notes** (outside 0–127 after Octave/Range/Distance) are dropped from the pool; if all are, the step is a rest.
- **LEGATO:** the new note-on goes out before the previous note-off; releasing all keys ends the note immediately.
- **Changing a lane's channel from the console triggers panic**, so the old channel isn't left with hanging notes. (In the engine itself, pending note-offs remember their channel.)
- **Timing source:** the engine is driven by the time it's handed (`update(nowUs)`), and `loop()` currently polls it every pass. CLAUDE.md suggests a hardware timer; the engine doesn't care which, so this can switch later.
- **Not handled yet:** SysEx and system realtime messages from MIDI in are dropped (not passed through).
- **Rows not built yet** (Velocity, Retrigger, Swing, ARP Lanes) show what the engine does today (AS PLAYED, OFF, STRAIGHT, UNLINKED), dimmed and not editable. Keys for unbuilt features (Hold, Menu, Play mode, mute, record, save) show a "NOT BUILT" toast.
- **Fonts:** rows use `6x13B`, not display.md's `7x13B`, because "Note Source" doesn't fit the label column at 7 px per character. The header uses `5x8` so all six items fit in 320 px. Everything else follows display.md.
- **Colours:** background is black everywhere (no grey frame/panel as in the mockup). The header bar (`#2a292e`) and selected row (`#f4f4f4`) use the mockup's chrome colours, which aren't in the display.md palette yet.
- **Shift:** hold for momentary, or tap alone to latch for the next key (the mockup's keyboard and on-screen key behaviours combined).
- **Preview simplifications:** FREE lanes are drawn static across the two-bar window (the mockup scrolls them); there are no flash highlights on edit; the other lane is not drawn as outlines yet.
- **Long-press Back** navigates on press and fires panic after 0.7 s.
- **CPU clock 120 MHz.** PIO USB host needs a multiple of 120 MHz; 240 MHz would be an overclock on the RP2350 (rated 150 MHz). 120 MHz is plenty for now.
- **Display 2.8", not 2.4".** Same 320×240 pixels, so no UI change; only the enclosure and PCB footprint are affected. The spec and display.md still say 2.4".
- **MIDI shield at 3.3 V** (its "5V" pin fed from 3V3 OUT), so the 6N138's output can't put 5 V on GP1 and MIDI OUT's idle level matches the Pico's TX. OUT current is about 3 mA instead of 5 mA; swap the OUT resistors to 33 Ω / 10 Ω if a synth doesn't respond.
- **Macropad key layout** is the same on the device and in the simulator: F13–F24, `[` `]` `/`, plus the mockup shortcuts (`ui::HidKeyboardDecoder`). Keys don't auto-repeat on the device yet.
- **USB host DMA:** the display initialises first, then the USB host is given an unclaimed DMA channel (it claims it itself).

## Next

Rest of build step 1, roughly in order:

1. Wire, flash and check the bring-up log (`docs/bringup.md`): display controller ID, colours and rotation; macropad mounts and keys; MIDI in → arp → MIDI out through a real synth. Program the macropad (F13–F24, `[` `]` `/`).
2. Hold/latch, swing, velocity modes (FIXED, ACCENT, RANDOM, AS PLAYED with Amount), retrigger (OFF, NOTE, BEAT 1/4, BEAT 1/2, BEAT 1 BAR, STEP END, with scope). Each lights up its ARP row.
3. External MIDI clock (24 PPQN in, auto/internal/external source), clock out, transport (start/stop/continue).
4. USB MIDI device on the native port; check timing with the USB host running; try 62.5 MHz SPI and partial redraws if frames are slow.

## Waiting on the user

- **Plugin:** try it in REAPER (or Logic) and the standalone app with Live via IAC; report anything that behaves differently from the simulator.

- **USB host:** swap to the second USB-A breakout, then the `?` output and the macropad's VID:PID and raw `HID` reports (bring-up log in `docs/bringup.md`).
- **MIDI:** whether the arp reaches a real synth (keyboard → MIDI IN, MIDI OUT → synth on channel 1).
- The open questions in CLAUDE.md (ports, display choice, panic in play mode) are still open.
