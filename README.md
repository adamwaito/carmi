# CARMI

Creative Arpeggio MIDI Instrument: a hardware MIDI arpeggiator and chord controller on a Raspberry Pi Pico 2, with a 12-key pad, one encoder and a 320×240 colour LCD.

- `CLAUDE.md`: project context for Claude Code (hardware, architecture, build order, open questions).
- `docs/CARMI-spec.md`: full feature and UI spec.
- `docs/mockup/carmi-mockup.html`: interactive mockup of every screen (open in a browser).
- `docs/mockup-reference.md`: how the mockup's JS maps to firmware modules.
- `docs/display.md`: screen layout, colour palette and U8g2 fonts.
- `firmware/platformio.ini`: starter PlatformIO config (Pico 2 + native tests).

## Getting started in VS Code

1. Make a folder (e.g. `carmi`), unzip this package into it, and run `git init`.
2. Install the **PlatformIO IDE** extension in VS Code, and the Claude Code extension if you haven't.
3. Open the folder in VS Code and start Claude Code there. It reads `CLAUDE.md` automatically.
4. Plug in the Pico 2. The first upload may need BOOTSEL held while plugging in; after that PlatformIO uploads over USB.

## A first prompt for Claude Code

> Read CLAUDE.md and docs/CARMI-spec.md. Scaffold the firmware as described in CLAUDE.md (engine / ui / hal libraries, native test env), then start build-order step 1: an arp engine in lib/engine with UP, DOWN, UP DOWN, CONVERGE, DIVERGE, PINKY UP, THUMB UP, PLAYED and RANDOM, plus rate, range/direction, gate, distance and octave, with native unit tests. Then wire it to serial MIDI in/out on the Pico 2 with the internal clock so I can play it from a keyboard. Ask me for pin numbers before writing pins.h.

Good follow-ups once that plays: USB MIDI and external clock; the display driver with one U8g2 font on screen; then the ARP tab.
