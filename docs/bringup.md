# Breadboard bring-up

The first hardware build: Pico 2, the 2.8" SPI LCD, the Arduino-style MIDI shield and the macropad on a USB host port. Everything is powered from the Pico's USB connection to the computer.

Pin assignments live in `firmware/src/pins.h`. Physical pin numbers below count the Pico 2's header from pin 1 (GP0, top left with USB at the top) down the left side to 20, then 21–40 up the right side. With the board turned the other way (USB at the bottom), pins 21–40 are on the **left**: pin 40 (VBUS) is bottom-left next to the USB, and the silkscreen marks 39 and 40 there. Check against those marks rather than counting from a side.

## 1. Wiring

### Display (2.8" 240x320 SPI TFT "V1.2")

Check that the **J1** pads on the back are not bridged (they bypass the 3.3 V regulator; with 5 V on VCC that would damage the panel).

| Display pin | Pico 2 |
|---|---|
| VCC | VBUS (pin 40) |
| GND | GND (pin 23 or 28) |
| CS | GP17 (pin 22) |
| RESET | GP21 (pin 27) |
| DC | GP20 (pin 26) |
| SDI(MOSI) | GP19 (pin 25) |
| SCK | GP18 (pin 24) |
| LED | GP22 (pin 29) |
| SDO(MISO) | GP16 (pin 21) |
| T_* and SD_* | not connected |

### USB host port (USB-A breakout) for the macropad

| Breakout | Pico 2 |
|---|---|
| VBUS | VBUS (pin 40) |
| D+ | GP26 (pin 31) |
| D− | GP27 (pin 32) |
| GND | GND (pin 33) |

**Plus a pull-down on each data line: 8.2 kΩ or less** (5 kΩ, e.g. two 10 kΩ in parallel, works well) from D+ to GND and from D− to GND, in addition to the wires above. The Pico 2's RP2350 A2 chip has erratum E9: an input pin's leakage can hold a weakly pulled-down line at about 2.2 V, and Raspberry Pi's advice is a pull-down of 8.2 kΩ or less. (With 5 kΩ the idle lines sit at about 0.5 V, which reads low, so the leakage is real.) 15 kΩ, the usual USB host value, is too weak for this chip.

Before wiring a breakout, check its socket: plug in a USB cable with the far end loose and measure D+ to D− on Ω 200. It must read "1" (open). The first breakout joined D+ and D− whenever a plug was inserted (see the bring-up log).

When measuring, put the meter's black probe on a Pico GND pin (e.g. pin 38), not a breadboard rail; a poorly seated rail gave misleading readings during bring-up.

### MIDI shield (run at 3.3 V)

| Shield pin | Pico 2 |
|---|---|
| 5V | **3V3 OUT (pin 36)**, not VBUS |
| GND | GND (pin 3) |
| TX / D1 | GP0 (pin 1) |
| RX / D0 | GP1 (pin 2) |

Set the shield's RX switch to **ON**. Before connecting RX/D0 to GP1: power up with only 5V and GND wired, and measure RX/D0 to GND with nothing in MIDI IN. It should read about 3.3 V. If it reads about 0 V, stop and check (the pull-up may be on the shield's 3V3 pin instead).

**Nothing to do here at first.** The shield's MIDI OUT has two resistors already soldered on the board (typically 220 Ω, sized for 5 V). At 3.3 V they let less current through, which most synths still read. Only if a synth ignores CARMI's MIDI OUT (and the log shows the arp is running) should you replace them on the shield: 33 Ω on the jack's pin 4 side and 10 Ω on its pin 5 side, the MIDI spec's values for 3.3 V. Send Claude a photo of the board first to identify them.

## 2. Flash

From `firmware/`:

1. First time only: hold **BOOTSEL** on the Pico while plugging in USB.
2. `~/.platformio/penv/bin/pio run -e pico2 -t upload`
3. `~/.platformio/penv/bin/pio device monitor` for the log (115200). The startup lines are printed before the monitor opens; type `?` to reprint them.

Later uploads reset the board automatically.

## 3. What should happen

The screen shows the ARP tab, the same as the simulator. The log (USB serial) shows lines like:

```
Display: ID 0x04 = ..., 0xD3 = ... (configured as ILI9341)
Display: looks like ILI9341
USB host: listening on GP26 (D+) / GP27 (D-)
CARMI: UI running on core 1
USB HID mounted: 1189:8890 instance 0 (keyboard)
HID 0: 00 00 68 00 00 00 00 00
key: MODE down
```

Every report from the macropad is printed raw (`HID n: ...`), and each one CARMI recognises is printed as a key event (`key: ...`).

MIDI: play a chord on a keyboard into MIDI IN; the arp comes out of MIDI OUT (lane A, channel 1, 1/16 at 120 BPM). Non-note messages pass straight through. Long-press Back is panic.

### Keys from the serial monitor (before the macropad is wired)

With `pio device monitor` open, click into the terminal and type. Each key is a tap; the screen responds as if the CARMI key were pressed, and the log prints `key: ...`.

| Type | CARMI key |
|---|---|
| arrow keys | Up / Down / Left / Right |
| Return | OK |
| Backspace or Esc | Back |
| Tab | Page |
| Space | Play/Pause |
| `m` / `h` / `n` | Mode / Hold / Menu |
| `s` | Shift (latches for the next key, so `s` then `m` switches lane) |
| `[` / `]` / `/` | encoder turn left / right / push |
| `!` | long-press Back (panic) |

This keeps working once the macropad is connected; both sources feed the same UI.

## 4. If something's off

| Symptom | Fix |
|---|---|
| Screen white or blank | Check VCC/GND, CS, DC, RESET; the backlight should still light. |
| Log says "looks like ST7789" | Set `LCD_IS_ST7789 1` in `pins.h`. |
| Colours wrong (red and blue swapped, or negative) | Tell Claude; it's `rgb_order` / `invert` in `lib/hal/src/hal/display.cpp`. |
| Picture upside down | `LCD_ROTATION 3` in `pins.h`. |
| No "USB HID mounted" line | Type `?`: the `USB host:` line shows D+/D− and whether a device is seen. With the macropad in, expect `D+ 1, D- 0`. **Both read 1** (both about 2.5 V on a meter): D+ and D− are joined somewhere, most likely in the breakout's socket (check it as above), or the pull-downs are too weak. **D+ 0**: the macropad has no power (VBUS about 5 V and GND at the breakout?) or D+/D− are swapped or on the wrong Pico pins. |
| Reports print but no `key:` lines | The macropad isn't sending CARMI's keys yet (see below), or its keys come on a non-keyboard interface; send Claude the log. |

## 5. Programming the macropad

CARMI reads the same keys in the simulator and on the Pico: **F13–F24** for the 12 keys in grid order (Mode, Hold, Play, Shift / Back, Up, OK, Page / Left, Down, Right, Menu), **`[` and `]`** for one knob's turns, and **`/`** for its push. The mockup's shortcuts (arrows, Return, Backspace, Tab, Space, M, H, N, Shift) also work, so even an unprogrammed keyboard is usable for testing.

These 12-key, 2-knob pads usually come with a Windows-only app. On a Mac, the open-source [ch57x-keyboard-tool](https://github.com/kriomant/ch57x-keyboard-tool) programs many of them from a YAML file; check it recognises yours and that `show-keys` lists F13–F24. If it doesn't support F13–F24, pick any unused keys and the mapping can change in one place (`lib/ui/src/ui/hid_keys.cpp`, plus `lib/hal_sim/src/hal_sim/sim_keys.cpp` for the simulator).

Turn the pad sideways if needed so its 12 keys form 4 across × 3 down, matching CARMI's grid.

## 6. Bring-up log

What happened on the breadboard, newest last. Read this before resuming bring-up in a new session.

### 2026-11-30 to 2026-12-05: display and serial keys working

- MIDI shield RX/D0 idles at **2.75 V** (measured with GP1 disconnected). Fine: the Pico reads it as high. The 6N138 runs below its 4.5 V rating at 3.3 V, so suspect it first if MIDI IN turns out flaky.
- Startup lines print before `pio device monitor` can open, so the firmware keeps them: **type `?`** to reprint them plus a `USB host:` status line.
- **Serial keys work:** characters typed in the monitor drive the UI (`key: ...` lines in the log, screen responds).
- **Display:** white screen at first; this was a wiring error, fixed by the user. Now the ARP tab draws correctly (colours and rotation not yet reported as wrong). The ID read returns `ffffffff` or `00000000`, so the module's SDO/MISO probably isn't driven. Harmless, since we only write. SPI write speed lowered from 40 to **10 MHz** in `lib/hal/src/hal/display.cpp` during the white-screen hunt; raise it again (20–40 MHz) once things are stable.
- **Pico orientation on this breadboard: USB connector at the bottom**, so pins 21–40 are on the **left** side (pin 40 bottom-left). The USB host wires first went to the right side (pins 8–10) by mistake and were moved.

### 2026-12-05 to 2026-12-06: USB host (macropad) not detected, in progress

**Current wiring (verified with the meter):**

- Breakout VBUS → Pico pin 40 (teal wire); D+ → pin 31 / GP26 (brown); D− → pin 32 / GP27 (red); GND → pin 33 (grey).
- Pull-downs: **two 10 kΩ in parallel on each of D+ and D−** (5 kΩ each) to a ground rail that's confirmed connected to GND. Pin 31 to pin 32, unpowered: 9.8 kΩ (correct; no short with nothing plugged in).
- Measure with the black probe on **Pico pin 38 (GND)**. Earlier readings taken against a breadboard rail or the breakout's GND were wrong (VBUS showed 2.4 V instead of 5 V); all power pins read correctly against pin 38: VBUS 5 V, VSYS 4.7 V, 3V3 3.3 V; breakout VBUS 5 V, breakout GND 0 V.

**Symptom:** no `USB device connected` / `USB HID mounted` line ever appears. `?` prints e.g. `USB host: D+ 1, D- 1, frame 8165, port ready, no device`. The frame counter increases, so the PIO USB host and its 1 ms timer run; the port never sees a valid connect.

**What's been ruled out:**

- Software build: the TinyUSB host and Pico-PIO-USB are compiled in (checked symbols: `pio_usb_host_init`, `hidh_init`, `tuh_task_ext`); `PICO_RP2350` is defined, so the library's E9 workaround is active.
- Wiring to the Pico, pull-down placement, rail grounding, VBUS/GND: all checked with the meter.
- The macropad and its cable work on a laptop.

**The finding (2026-12-06): the USB-A breakout's socket is faulty.** With **both** data wires pulled off the Pico (only the pull-downs, VBUS and GND connected), plugging in a device puts both data lines high:

| Device | D+ | D− | Expected |
|---|---|---|---|
| Macropad (full speed) | 3 V | 3 V | D+ about 2.5 V, D− 0 |
| USB mouse (low speed) | 2.5 V | 2.5 V | D+ 0, D− about 2.5 V |

With nothing plugged in, D+ and D− are 9.8 kΩ apart, so the short only appears when a plug is inserted: the socket's contacts are probably bent or touching. Both lines high is an invalid USB state, so the host waits forever.

**Corrections to earlier conclusions:** D− reading 2.2 V with 10 kΩ pull-downs was blamed on erratum E9. It was almost certainly this socket fault instead. The pull-downs were still changed to 5 kΩ, which is within the E9 guidance anyway. The `?` line's D+/D− values are suspect (the pins are under PIO control and E9-affected); trust the meter over them.

**Next steps:**

1. Optional confirmation: Pico unpowered, plug just a cable into the breakout (far end loose), Ω 200 between the breakout's D+ and D− pins. Near 0 confirms the socket short.
2. Swap in the **second USB-A breakout** (check its socket first, as in section 1), or use a cut USB-A cable (red VBUS, white D−, green D+, black GND, but verify each with the meter).
3. Reconnect D+ to pin 31 and D− to pin 32, keep the 5 kΩ pull-downs, plug in the macropad and type `?`. Expect `USB device connected: address 1, xxxx:xxxx`, `USB HID mounted: ... (keyboard)`, then `HID n: ...` lines when keys are pressed.
4. Then: record which raw reports each key and knob sends, decide whether to program the pad (F13–F24, `[` `]` `/`, section 5) or remap CARMI to what it sends; and test MIDI through a real synth (not done yet).

**If the new breakout still fails** (both lines behave correctly on the meter but nothing mounts): suspect the firmware. Ideas: enable TinyUSB host logging (`CFG_TUH_LOG_LEVEL`), try the USB host at 240 MHz, try a different DMA channel, check `?`'s port line for `device (full speed)` after plugging in.
