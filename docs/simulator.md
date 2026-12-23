# Desktop simulator

The real engine and UI running on a Mac: the 320×240 screen in a window, played from your keyboard or macropad, with MIDI in and out through CoreMIDI. Use it to build and try screens before the Pico 2 arrives.

What carries over to the device unchanged: everything in `lib/engine` and `lib/ui`, and the LovyanGFX drawing and U8g2 fonts in `lib/gfx`. Only `lib/hal_sim` (window, keys, Mac MIDI) is simulator-only; the device uses `lib/hal` instead.

What it can't tell you: real SPI/DMA frame times, how the IPS panel's colours look, how the encoder feels, and timing jitter on the chip.

## Setup (once)

```
brew install sdl2 rtmidi pkg-config
```

## Build and run

From `firmware/`:

```
~/.platformio/penv/bin/pio run -e sim
.pio/build/sim/program
```

The window opens at 3× (960×720). Options:

| Option | What it does |
|---|---|
| `--in NAME` | Also listen to the MIDI input whose name contains NAME (case-insensitive), e.g. `--in keystep` |
| `--out NAME` | Also send to the MIDI output whose name contains NAME, e.g. `--out "usb midi"` |
| `--list` | List MIDI ports and quit |
| `--scale N` | Window scale, 1–6 (Left Option + 1–6 also zooms while running) |
| `--selftest` | Play a chord into CARMI's own ports and check the arp comes back, then quit |
| `--shot file.bmp` | Render one frame without a window and quit (see below) |

It always creates two virtual MIDI ports, **CARMI In** and **CARMI Out**, so a DAW or soft synth can connect to it directly.

### Hearing it

- **Hardware synth:** `--in <your keyboard> --out <your MIDI interface>`. Turn Local Control off on the synth if it's also the keyboard (the single-synth loop from the spec).
- **Soft synth or DAW:** run with `--in <your keyboard>`, then pick **CARMI Out** as the MIDI input of a track or synth. Make sure that track isn't also listening to the keyboard directly.

The internal clock starts at 120 BPM when the simulator starts; Play (Space) stops and starts it.

## Keys

The mockup's shortcuts and a macropad layout work at the same time.

| CARMI key | Computer keyboard | Macropad sends |
|---|---|---|
| Mode | M | F13 |
| Hold | H | F14 |
| Play/Pause | Space | F15 |
| Shift | Shift (hold, or tap to latch for one key) | F16 |
| Back | Backspace or Esc (hold 0.7 s: panic) | F17 |
| Up | ↑ | F18 |
| OK | Return | F19 |
| Page | Tab | F20 |
| Left | ← | F21 |
| Down | ↓ | F22 |
| Right | → | F23 |
| Menu | N | F24 |
| Encoder turn | `[` and `]`, or mouse wheel | `[` and `]` |
| Encoder push | `/` (hold and turn: coarse) | `/` |

To use the macropad, program it (VIA, QMK, or its own app) to send F13–F24 in grid order, left to right and top to bottom (Mode, Hold, Play, Shift / Back, Up, OK, Page / Left, Down, Right, Menu), with the encoder sending `[` / `]` and its push sending `/`. The table lives in `lib/hal_sim/src/hal_sim/sim_keys.cpp` if you'd rather use other keys.

## What works

The ARP tab: every row, the Shift secondaries, the live preview with playhead (two bars at the tempo; FREE lanes show their own timing), lane switching with Shift+Mode, transport, and panic. Rows the engine doesn't have yet (Velocity, Retrigger, Swing, ARP Lanes) show dimmed with "NOT BUILT YET" in the hint bar. PATCH, STEPS, VELO and CHORD are placeholders; Hold, Menu, Play mode, mute, record and save show a "NOT BUILT" toast.

## Screenshots

`--shot` draws one frame headless, after pressing keys and holding notes. Handy for checking a layout or attaching to a note:

```
.pio/build/sim/program --shot arp.bmp --notes 60,64,67 --keys "DOWN,+SHIFT,RIGHT" --ms 700
sips -s format png arp.bmp --out arp.png
```

`--keys` takes key names (`MODE HOLD PLAY SHIFT BACK UP OK PAGE LEFT DOWN RIGHT MENU`); `+KEY` / `-KEY` press or release only (e.g. hold Shift), `ENC+` / `ENC-` turn the encoder, `CLICK` pushes it. `--notes` are held on channel 1 while the transport runs for `--ms`.
