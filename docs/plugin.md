# CARMI plugin (VST3 / AU / standalone)

The real engine and the real firmware UI as a plugin, for trying CARMI in a DAW. The WebView shows the firmware's own 320×240 screen (drawn by `lib/ui`, exactly as on the device) beside clickable keys and an encoder. Nothing about behaviour lives in the plugin: it hands host MIDI to `carmi::Engine` and key presses to `ui::App`, the same way the simulator and the Pico do.

Code: `plugin/` (CMake + JUCE). It compiles `firmware/lib/engine`, `lib/ui` and `lib/softgfx` unchanged.

## Build

JUCE 8 or later is needed. The default location is `~/Developer/JUCE` (JUCE 9.0.2 is there now); pass `-DCARMI_JUCE_DIR=...` to use another.

```
cmake -S plugin -B plugin/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build plugin/build
```

The build installs `CARMI.vst3` and `CARMI.component` into `~/Library/Audio/Plug-Ins/`. The standalone app is `plugin/build/CARMI_artefacts/Release/Standalone/CARMI.app`.

Headless checks (arp timing at 48 kHz, an edit through the UI, host tempo and transport, saved state, frame drawing):

```
cmake --build plugin/build --target CARMI_Check
plugin/build/CARMI_Check_artefacts/Release/CARMI_Check
```

## Using it

It's a **MIDI effect**: MIDI in, MIDI out, no audio.

- **REAPER:** put CARMI on a track before a synth in the same FX chain (or route its MIDI out to another track). Record-arm the track with a MIDI input.
- **Logic:** the AU appears under MIDI FX.
- **Ableton Live** doesn't pass MIDI out of third-party plugins. Use the **standalone app** instead: Options → Audio/MIDI Settings, pick your keyboard as MIDI input and an IAC bus as MIDI output, then use that IAC bus as a MIDI track input in Live.

Keys are the same as the simulator: arrows, Return = OK, Backspace = BACK (hold for panic), Tab = PAGE, Space = PLAY, M/H/N = MODE/HOLD/MENU, Shift, `[` `]` to turn the encoder, `/` to push it, and F13–F24 for a macropad. To use the encoder, scroll, drag the knob up or down, or click it for OK. Alt+drag is press-and-turn (coarse). Hosts sometimes keep keys like Space for themselves; clicking the plugin window first usually gives it the keys.

## How it maps the device

| Device | Plugin |
|---|---|
| Core 0: MIDI + engine | Audio thread. The engine runs on sample time: `update()` is called every 16 samples and its output is stamped at that point in the block |
| Core 1: UI + LCD | Message thread: `ui::App` at 60 Hz, drawing into `softgfx::FbCanvas`. The WebView fetches the frame as raw RGB565 (`/frame.bin`) |
| SPSC queues | The same `RingBuffer<EngineCommand>` / `RingBuffer<EngineSnapshot>` |
| Internal clock from power-up | The same. It follows the **host tempo**, and the pattern restarts when the host transport starts. Start playback on a beat; the plugin doesn't line its steps up with the host's bar position yet |
| Presets (not built) | The host saves both lanes' settings with the project (XML, versioned) |

`lib/softgfx` is a small `ui::Canvas` over a plain framebuffer with its own U8g2 decoder, because LovyanGFX on macOS needs SDL. Its output is pixel-identical to LovyanGFX's. This was checked across all seven UI fonts, triangles, rects and five ARP-tab states. The U8g2 font data and the role → font table now live there, and `lib/gfx` uses the same table.

## Differences from the device

- The header's CLOCK still reads INT while the plugin is following the host tempo, because the clock-source UI isn't built yet.
- SysEx and realtime messages are dropped, as in the firmware today.
- The pattern isn't aligned to the host's song position (see above).
