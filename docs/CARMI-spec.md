# CARMI: Hardware Arpeggiator Plan

Nov 3, 2026 · @Adam

**CARMI** (Creative Arpeggio MIDI Instrument) is the project's working title.

## Features

### Concept

- A MIDI arpeggiator box that sits between a keyboard and a synth, or after a sequencer. It also works as a standalone controller: in play mode its own keys play chords, with its own transport and internal clock.
- It supports the single-synth loop: the synth's MIDI out goes to the arp, the arp's out goes back to the synth's MIDI in, with Local Control off on the synth.
- It passes all non-note MIDI straight through: CCs, pitch bend, mod wheel, program changes and sustain.
- A 12-key grid, one encoder and a color LCD (see Controls and Display).

### Signal flow

Note source → mode → offset/mute editor → output (see Playback and audition for note sources)

### Core parameters

- Mode, rate, range, gate, distance, octave. Octave (−3 to +3, default 0) shifts the lane's whole output, e.g. to set one lane as a bassline and the other higher; it sits beside Range and Distance and doesn't affect incoming notes or Root zones.
- Hold/latch.
- Swing.
- Velocity: as played, fixed, accented, or random accents.

**Secondary parameters (Shift)**

On the Arp tab, holding Shift reveals each setting's secondary option. The secondary shows small and dim at the right of its row; while Shift is held, those values highlight, rows without one dim, and ◀▶ or the encoder edit the secondary instead of the main value. The hint bar names the selected row's secondary (e.g. SHIFT: SYNC/FREE). Coarse adjustment stays on encoder press-and-turn.

| Setting | Secondary | Notes |
| --- | --- | --- |
| Mode | Seed (RANDOM); entry to the Chain editor (OK on the Mode row) | Re-rolls or opens the mode's sub-screen |
| Rate | SYNC / FREE | FREE sets the rate in milliseconds, ignoring tempo |
| Range | Direction: UP / DOWN / BOTH | Octave repeats go above, below, or around the held notes |
| Gate | % / FIXED / LEGATO | FIXED sets length in ms, so it stays put when rate changes |
| Distance | CHROMATIC / SCALE | SCALE counts in scale degrees, keeping repeats in key |
| Velocity | Amount | The fixed level, accent strength, or random depth |
| Retrigger | Scope: BOTH / ARP / EDITOR | The "first note only" Note variant may also live here |
| Swing | Grid: 16TH / 8TH | Which subdivision gets swung |
| ARP Lanes | Which parameters are linked | Home for unlinking individual parameters |

**Free rate in the preview**

- A FREE lane has no bar grid, so the preview switches to a scrolling timeline for it: blocks drift right to left at the lane's own speed past a fixed point, with faint time lines every 0.5 s moving with them.
- On a synced lane's bar view, a FREE other lane drifts across it while the synced lane keeps its fixed bars and moving playhead.
- When the lane on screen is FREE (including when both are), there's no playhead: notes simply light up as they sound.
- Retrigger BEAT options don't apply in FREE; the value shows struck through.

### Arp modes

- A wide library, built as "sort the held notes, then walk through them" so new modes are cheap to add.
- **Chain mode:** up to 4 modes played in sequence. The chain advances after N steps, and each slot has its own repeat count.

### Combined offset/mute editor (Digitone-style)

- Cursor-based. Each step gets an offset of up to ±24 semitones, or is muted. Press and turn (coarse adjustment) jumps by octaves.
- Each pattern is set to Chromatic or Scale. Scale shares one key/scale setting with the chord generator, and is the default when a key is set.
- Works on top of any mode. With a single held note, it becomes a custom melody that starts from a flat bar of one note.
- Has its own length (1–16), plus a **Link** setting that follows the arp's cycle length. A different length from the arp gives polyrhythmic phrases.
- **Per-step probability:** each step can be assigned a chance of playing (0–100%). When a step doesn't fire, it's treated as a rest.

### Timing

- **Retrigger (Ableton-style):** Off / Note / Beat, with a rate setting for Beat, plus Step End: the arp restarts whenever the step editor's pattern ends, so the editor length sets an uneven arp length (e.g. a 12-step arp). Note mode has a "first note only" variant for legato chord changes.
- **Retrigger scope:** reset the arp, the editor, or both.
- **Clock:** internal tempo and external MIDI clock.

### Chord modes

- **Key Chords:** the play keys trigger chords from the chord pool. Root source: ASSIGNED, INCOMING/ROOT, INCOMING/OFF or ROOT.
- **Key Notes:** the play keys play assigned notes per button, transposing the running arp to that note. Adding and removing held notes may come later as a setting.
- **Seq Chords:** chords play in sequence from the chord sequencer, with the same root sources as Key Chords. With an INCOMING source, one incoming note transposes the whole sequence.
- **Root sources:**
  - ASSIGNED: each key or slot has its own root note.
  - INCOMING/ROOT: an incoming MIDI note sets the root; with nothing held, it falls back to the master root key.
  - INCOMING/OFF: an incoming note sets the root; with nothing held, nothing plays.
  - ROOT: each key or slot sits on a scale degree from the master root key (I, ii, iii…), so everything stays in key. This is the default.
- **Staging:** version 1 could be Key Chords and Seq Chords with the ROOT and ASSIGNED sources, plus the default chord pool. Key Notes, the INCOMING sources, the custom chord editor and saved collections would follow.
- **On-screen labels:** INCOMING/ROOT shows as IN→ROOT and INCOMING/OFF as IN ONLY.

### Chord pool

- Chords assigned to keys and sequencer slots are picked from a chord pool.
- The default collection contains commonly used chord configurations.
- Users can save their own collections of chords, including custom chords made with a piano roll tool or played in from an external keyboard.
- **Default pool:** the diatonic chords of the current key, so picking a key and pressing keys gives in-key chords out of the box.
- **Storage:** chords are stored as intervals from the root (a major seventh is 0, 4, 7, 11), so any chord works on any root. Presets keep their own copy of each chord they use, so editing the pool never breaks a preset.
- **Note limit:** 6–8 notes per chord.
- **Custom chord entry:** a piano roll of 12 semitones × 2 octaves (Up/Down picks a note, OK toggles it). From an external keyboard, hold the chord and press OK; intervals are measured from the lowest note.
- **Names:** version 1 shows the intervals or lets users name chords; auto-detected names like Cmaj7 may come later.

### CHORD tab

One 8-cell grid (2×4) that is both a map of the 8 play keys and the 8-slot chord sequencer.

- **Keypad mapping:** chord keys I–IV are the middle keypad row (Back, Up, OK, Page) and V–VIII the bottom row (Left, Down, Right, Menu), so the grid's reading order matches the keys and the sequence order.
- **Modes** (Shift+Left/Right): Key Chords, Key Notes, Seq Chords. In the key modes, cells show what each play key triggers; in Seq Chords, the same cells are slots played in order, top row first.
- **Each cell shows:** key or slot number and its key glyph, roman numeral, chord name, notes; in Seq Chords, the slot length as 16 ticks. The playing cell is highlighted; rests and slots past the sequence length draw dashed.
- **Controls:** Left/Right move between cells; Up/Down change the chord shape from the pool (triad, 7th, 6th, sus2, sus4, add9, 9th, power); Shift+Up/Down change the scale degree. In Seq Chords the encoder sets slot length (1–16 steps) and Shift+encoder sets the number of slots (1–8). OK opens the chord pool browser for the selected cell (rests are chosen there too).
- **Recording:** in Seq Chords, arm record (Shift+Play), switch to play mode and press chord keys to fill slots in order.

### Chord pool browser

Opened with OK on a CHORD tab cell; picks the chord for that key or slot.

- **Groups** (Left/Right): Diatonic (triads on each degree), 7ths, Color (6th, sus2, sus4, add9, 9th, power on the cell's degree), Custom (saved custom chords plus "+ New custom chord"), and Rest in Seq Chords.
- **Chords** (Up/Down or encoder): each row shows roman numeral, name and notes. Moving to a chord applies it straight away, so you hear it while browsing.
- **Preview panel:** roman numeral, chord name and a two-octave mini keyboard with the chord's notes lit.
- OK keeps the choice, Back cancels and restores the previous chord, Page opens a custom chord for editing. The readout shows what the cell was before.

### Custom chord editor

A piano roll across 24 semitones (two octaves) up from the cell's root.

- Left/Right (or encoder) move along the notes, Up/Down jump an octave, OK adds or removes a note. Each added note plays as it's added.
- The root always stays on; up to 8 notes per chord.
- Readout: detected name (e.g. Cmaj9, or \* when unrecognised), the intervals, and the note count. Holding a chord on an external keyboard captures it.
- Back returns to the pool with the chord selected. New chords are named USER 1, USER 2…

### Chain editor

Opened with OK on the Arp tab's Mode row when Mode is CHAIN.

- Four slots, each with a mode (or OFF) and a repeat count (×1–×8). Left/Right select a slot, Up/Down change its mode, the encoder sets repeats.
- Each slot shows its mode, a mini drawing of the pattern in the lane's color, the repeat count and its length in steps.
- A timeline below shows how the whole chain divides up, with a playhead while playing; the readout shows the total length.
- Back (or OK) returns to the Arp tab.

### Play mode screen

A version of the CHORD grid with no tabs, for performing.

- **Parameter strip** along the top (where the tabs sit): the current lane in its color, then the live parameters Rate, Gate, Octave, Tempo, Swing and Split, each with its value. The highlighted one is what the encoder changes; clicking the encoder moves to the next. Split dims when there is no keyboard split.
- **Grid:** the 8 chord keys, larger than on the CHORD tab, laid out like the keypad. The chord currently playing is highlighted.
- **Activity row** under the grid: each lane in its color with the note it's playing (or MUTED, OFF, INPUT); the current lane is underlined. The middle shows the chord mode, or the sequence position and record slot in Seq Chords.
- **Hints:** the encoder's current parameter and "click: next"; with Shift, the Shift combinations (lane, mute, record).
- **Shift set:** with Shift held or latched, the strip switches to a second set of live parameters: Mode, Range, Distance, Velocity, Retrigger and Note Source, highlighted in magenta. The encoder edits and clicks through this set the same way, and each set remembers its own selection.

### Chord sequencer

A note source for the arp, not a general sequencer.

- Up to 8 slots. Each slot has a chord from the chord pool, a pitch offset from the root key (scale degrees by default, following the Chromatic/Scale switch) and a length of up to 16 clock steps (16ths of a bar, so timing stays stable when the arp rate changes).
- Root source as set in Seq Chords mode. Both lanes follow the same sequence.
- **Entering chords:** arm record (Shift+Play), then press chord keys in play mode. Each press fills the next slot with a default length. Live recording quantized to the beat or bar may come later.
- **Editing:** slots appear as a row of boxes. Left/Right moves between slots, Up/Down picks the slot's chord from the pool, Shift+Up/Down sets its pitch offset, the encoder sets its length, and OK turns a slot into a rest.
- Each chord change counts as a new chord for retrigger.
- Saved with the preset, one chord sequence per preset.

### Playback and audition

When Play is pressed, the arp plays from the first available source:

1. Notes held or latched (external keyboard or chord keys). These always win.
2. The chord sequence, if one exists.
3. The last chord played.
4. A default audition chord: the I chord in the global key and scale, chosen on the chords screen.

- The screen shows the current source (HELD, SEQ, LAST or AUDITION).
- Held notes interrupt an audition; the arp returns to the audition chord on release, unless Hold is on.
- Play and Shift+Play (record) work the same in edit and play modes, so you can edit while listening.

### Two arp lanes

- Each lane has an assignable MIDI channel. Both lanes can share the same channel, so two arps can play one sound together.
- Lane B follows lane A by default. Any parameter can be unlinked to set its own value (most likely rate, mode, octave, editor pattern and MIDI channel).
- Same-note overlaps: the box counts which lanes (and Thru zones) are holding each note on each channel. A note that's already sounding gets a note-off then note-on, so the rhythm still comes through. The final note-off is only sent when the last holder lets go, so one lane never cuts the other short. This also covers long gates where a note overlaps its own retrigger.
- **Note source per lane:** Chords (follows the chord engine: Key Chords, Seq Chords or Key Notes), Input (notes from an external keyboard or sequencer, ignoring the chord engine) or Off (silent, settings kept).
  - By default both lanes follow the chord engine. The source is another parameter Lane B can unlink.
  - Examples: Lane A on Chords and Lane B on Input gives a chord-sequence arp plus a live arp from a keyboard; both on Input gives two arps of what you play.
  - One chord engine and one chord sequence per preset; lanes choose whether to listen to it. The play keys always drive the chord engine, and Input lanes only listen to external MIDI.
  - The screen shows each lane's source, e.g. A: SEQ · B: IN.

### PATCH tab

Whole-patch setup and routing in one place, combining the patch settings and the keyboard split. It is the first tab, but CARMI opens on ARP; PATCH is one Back away. Everything here saves with the preset.

- **Rows:** Tempo, Key, Scale, ARP1 MIDI, ARP2 MIDI, Zones (1–4), then the selected zone's Zone, Send To, Channel, Transpose and Split At.
- Zone rows only show settings for the selected zone, so the list doesn't grow with zone count. With one zone (no split), Zone and Split At are hidden.
- **Channel** applies to Thru zones; zones sent to a lane use that lane's channel.
- **Split At:** the encoder moves it, and OK starts Learn (play a key to set it). The first zone always starts at the low end.
- **Visual:** the lanes' channel routing (flagging a shared channel), a list of zones with ranges and destinations, the keyboard strip with colored zones and split points, and the patch's tempo, key and diatonic chords.
- **Header:** Tempo and MIDI channels shown in the header are edited here. Clock stays a global setting; Transport and Hold are live states set by their keys.

### Keyboard split

Splits incoming notes from an external keyboard into zones, e.g. an arp bassline with one hand and a non-arp lead with the other.

- Up to 4 non-overlapping zones across the incoming range (up to all 88 keys). Overlapping zones (layers) may come later.
- **Zone destination:** Lane A, Lane B, Thru (passes notes out unprocessed), Root (sets the chord engine's root for the INCOMING sources) or Off.
- **Per zone:** output MIDI channel and octave transpose, labeled Transpose on screen to keep it distinct from the arp's Octave (Transpose shifts notes going into a lane; Octave shifts what the lane plays).
- **Setting split points:** select a split point and move it with the encoder (the screen shows the note name), or use Learn: press a key on the keyboard and the split lands there.
- **Display:** a keyboard strip with each zone in its own color and split points marked.
- **Sustain pedal:** goes to Thru zones; arp lanes sustain with Hold.
- **Saved per preset,** with a global default for new presets.
- **UI:** on the PATCH tab, alongside the patch's other routing settings.
- Split position is one of the live parameters the encoder can cycle to in play mode.
- A Thru zone can share a lane's MIDI channel (e.g. one poly synth playing both the arp and the lead). Note tracking keeps them from cutting each other off.

### Controls (prototype)

- Prototype on an off-the-shelf macro keypad (a 12-key pad with an encoder matches this layout), with a custom PCB later.
- **Layout:** a 4×3 grid of keys with the encoder above the top-right corner, plus a power switch. Directions on the left, encoder on the right (Game Boy / Dirtywave M8 style).
  - Top row: Mode, Hold, Play/Pause, Shift
  - Middle row: Back, Up, OK, Page
  - Bottom row: Left, Down, Right, Menu
- **Play mode:** the top row stays as function keys; the 8 lower keys become chord keys I–VIII (a full octave).
- **Mode:** tap toggles play mode; hold for a momentary peek back into the edit keys.
- **Hold:** hold/latch, in both modes.
- **Play:** start/stop in both modes, so you can edit while listening. **Shift+Play** arms record.
- **Shift:** a function key in both modes, so Shift combinations work while playing.
- **Page:** next tab or page. Screens are tabs across the top, left to right: PATCH · ARP · STEPS · VELO · CHORD. CARMI opens on ARP (and returns to the last tab used after the menu or a load); PATCH is one Back away. Back on PATCH does nothing. **Back:** go back one step: the previous tab at the top level, or out of a deeper screen or the menu.
- **Menu:** opens Save, Load, Revert and Settings (edit mode; it's chord key VIII in play mode).
- **Encoder:** turn to edit the selected value. In edit mode, press and turn for coarse adjustment, and click to confirm, the same as OK. In play mode, turning adjusts a live parameter and clicking cycles which one (rate → gate → octave → tempo → swing → split point), shown on screen.
- **Lanes:** Shift+Mode switches between lanes A and B, in both modes.
- **Shift+OK:** quick save to the current slot. **Shift+Hold:** mute or unmute the current lane, in edit and play mode. The muted lane's tab label is struck through and it dims in the visualizers.
- **Shift+Back:** undo, single level. Restores the pattern as it was before the last edit, mute, fill or randomize.
- **Long-press Back:** panic. Sends all notes off on every channel and clears hold.

### Controls quick reference

Every control and combination the plan currently defines, grouped by where it applies.

| Where | Control | What it does |
| --- | --- | --- |
| Anywhere | Encoder turn | Edit the selected value (in play mode, the live parameter) |
| Edit mode | Encoder press + turn | Coarse adjustment |
| Edit mode | Encoder click | Confirm (same as OK) |
| Play mode | Encoder click | Cycle the live parameter (rate → gate → octave → tempo → swing → split point) |
| Anywhere | Play | Start / stop |
| Anywhere | Shift+Play | Arm record |
| Anywhere | Hold | Hold/latch |
| Anywhere | Shift+Hold | Mute or unmute the current lane |
| Anywhere | Mode (tap) | Toggle play mode |
| Anywhere | Mode (hold) | Peek back at the edit keys while held |
| Anywhere | Shift+Mode | Switch between lanes A and B |
| Edit mode | Page | Next tab or page |
| Edit mode | Back | Go back one step: previous tab at the top level, exit deeper screens |
| Edit mode | Shift+Back | Undo the last change (single level) |
| Edit mode | Back (long press) | Panic: all notes off, hold cleared |
| Edit mode | Shift+OK | Quick save to the current slot ("SAVED 07") |
| Edit mode | Menu | Open the menu |
| Play mode | Lower 8 keys | Chord keys I–VIII |
| Steps page | Left/Right | Move the step cursor |
| Steps page | Up/Down or encoder | Step pitch |
| Steps page | Shift+Up/Down | Step probability |
| Steps page | Shift+Left/Right | Pattern length (1–16, then LINK) |
| Steps page | OK | Mute or restore the step |
| Velocity page | OK | Cycle normal → accent → ghost → normal |
| Velocity page | Up/Down or encoder | Fine-tune exact velocity |
| Velocity page | Shift+Up/Down | Fill with an accent pattern or randomize |
| Chord sequence | Left/Right | Move between slots |
| Chord sequence | Up/Down | Change the slot's chord |
| Chord sequence | Encoder | Set the slot's length |
| Chord sequence | OK | Turn the slot into a rest |
| Menu | Encoder turn | Scroll options or slots |
| Menu | OK | Select, load, or save (overwriting asks to confirm) |
| Menu | Back | Leave the menu |

### Display

- Leaning toward a \~2.4" IPS color LCD (320×240, SPI, e.g. ST7789 or ILI9341) for more room and fewer page turns, with a Dirtywave M8-like look: black background, pixel font, and a small palette where each color has a fixed meaning.
- **Fonts:** all on-screen text uses U8g2 bitmap fonts (X11 group: https://github.com/olikraus/u8g2/wiki/fntgrpx11), drawn through LovyanGFX or Arduino_GFX. The mockup's VT323 web font is only a stand-in. Sizes and font names are in `docs/display.md`.
- Alternative: a 2.7" 256×128 grayscale OLED (SSD1363) for maximum contrast.
- A smoked or tinted acrylic window over the screen deepens blacks and hides the screen's edges. The backlight is dimmable.
- **Hint bar** along the bottom: 2–4 context-sensitive key hints. It changes to show combinations while Shift is held, shows where Back goes, and can be hidden in settings.

### Hardware direction

- Microcontroller: Raspberry Pi Pico 2 (leading choice).
- Keys: MX-style 5-pin switches in hot-swap sockets. Per-key addressable LEDs (SK6812 mini-E) are optional.
- One main PCB holding the Pico, keys, encoder, MIDI circuits and a display header, with the display raised on standoffs and components underneath. The board isn't limited to 100×100mm; a separate jack board is an option.
- Fabrication: an international fab (JLCPCB, PCBWay) with economy shipping is cheapest for prototypes.

### Editor pages

Page moves to the next page and Back to the previous one.

**Page 1: steps**

- Left/Right moves the step cursor.
- Up/Down (or encoder) changes the selected step's pitch.
- Shift+Up/Down changes its probability. Shift+Left/Right sets the pattern length (1–16, then LINK).
- OK mutes or restores the step.
- Display: each step is a pitch bar above or below a center line. Probability shows as the bar's fill (solid for 100%, sparser dots for lower), muted steps as hollow outlines, and the selected step's exact values in a small readout along the bottom.

**Page 2: velocity**

- OK cycles the selected step: normal → accent → ghost → normal.
- A fine-tuned step counts as an accent or ghost, so OK resets it to normal.
- Up/Down (or encoder) fine-tune the exact velocity.
- Shift+Up/Down fills the page with an accent pattern or randomizes it.
- Accent and ghost levels are global settings, so changing them re-tunes every accented or ghosted step at once.
- Display: tall, medium and short bars for accent, normal and ghost, with a label (ACC, GHOST, or the exact value) in the readout.
- Normal steps follow the Arp tab's Velocity setting (fixed, accent, random or as played); accent, ghost and fine-tuned steps override it.
- Shares the step editor's length and position; Shift+Left/Right sets length here too, and steps muted on the Steps page show greyed.
- Shift+Up/Down steps through fill patterns (e.g. accent on the beat, offbeat accents, ghosted 16ths, random, clear).
- Display: dashed lines mark the global accent and ghost levels; normal steps that follow a varying arp velocity draw hatched.

### Global settings (starting set)

- **Input channel:** omni or a specific channel.
- **Clock source:** internal, external, or auto (use external clock when present).
- **Clock out:** on or off.
- **Global key and scale:** moved to the PATCH tab and saved per patch.
- **Accent and ghost levels.**
- **Screensaver:** dim after idle (prevents OLED burn-in, lowers the LCD backlight).

Candidates to add later: pass-through filter, unprocessed-note handling, MIDI loop guard, CC remote control, program change, transport response, default tempo, chord voicing defaults, input velocity curve, brightness, hint bar on/off, encoder direction and acceleration, long-press timing, startup preset, SysEx preset backup, firmware version and factory reset.

### Saving

- **Autosave** keeps the current working state, written a few seconds after the last change, so nothing is lost at power-off.
- **32 preset slots**, numbered, each with a name (see Naming below).
- **Quick save:** Shift+OK saves to the current slot, with a brief confirmation on screen (e.g. "SAVED 07"). No overwrite prompt, since you're already working on that slot.
- **Storage:** LittleFS on the onboard flash. Each preset is its own file, and global settings are saved separately so loading a preset never changes MIDI or clock setup.
- Each file stores a format version number, so future firmware can read older presets.
- Saves happen on explicit action or while the transport is stopped, to avoid MIDI timing hiccups.

**Naming**

- Default format: **U01-UpDownUp**. "U" for user, then the slot number, then the arp mode used in the saved setting. The "U" leaves room for factory presets later (e.g. F01).
- The prefix is generated from the slot number, not stored, so moving or copying a preset updates it automatically.
- The name part can be edited or added to by the user, up to 10 characters (subject to change once the screen layout is tested).
- Each mode has a short name that fits the limit (e.g. ConvDiv, PinkyUp). Chain mode defaults to "Chain" or its first two modes (e.g. Up>Conv).
- The name stays automatic until edited: if it's still the default and the mode changes, the next save updates it. Once edited by the user, it stays as typed.
- Duplicate names are fine, since the slot number keeps presets distinct.

### Menu

Opened with the Menu key (edit mode). Back goes up a level; Menu closes it from anywhere. The tab row shows the path (e.g. MENU ▸ SAVE ▸ NAME). The header shows \* after the preset name when there are unsaved changes.

- **Menu root:** four large rows, Save, Load, Revert and Settings, each with a one-line description. The title line shows the current preset and whether it has unsaved changes; Revert reads "Nothing to revert" when there are none.
- **Save:** a 4×8 grid of the 32 slots (number, name or — for empty, ● on the current one). Arrows or the encoder move; a line underneath says whether the slot is empty, current, or will be overwritten. OK goes to naming.
- **Name editor:** U05- prefix plus 10 character boxes. Left/Right move between characters; Up/Down or the encoder roll through letters, digits and a few symbols, with the previous and next characters shown above and below. The name stays automatic until edited. OK saves, asking first before overwriting another preset.
- **Load:** a scrolling list of all 32 slots (empty ones as — EMPTY —, the current one marked), with a preview panel showing the selected preset's name, mode and tempo. OK loads, asking first if there are unsaved changes.
- **Revert:** asks for confirmation, then restores the preset to its last save.
- **Settings:** a list of the global settings, value on the right; Up/Down choose, Left/Right or the encoder change. A footer notes that key, scale, tempo and channels live on the PATCH tab, plus the firmware version.
- **Confirmations** appear as a dialog over the screen: OK for yes, Back for no.

* **Save:** choose a slot (1–32) and optionally a name, then OK. Overwriting an occupied slot asks for confirmation.
* **Load:** scroll the slots with the encoder (numbers, names, and empty slots shown), then OK to load.
* **Revert:** discard changes since the last load or save.
* **Settings:** the global settings list.

### Future ideas

- **Companion synth stick:** a tiny mono or duophonic synth module with an audio out, controlled from the box's encoder and pages. It should feel like a plug-in attachment rather than a device on cables. Options: true USB host, a dual-plug stick (power-only USB-A plus TRS MIDI), or a dedicated expansion port. A labeled power-only USB port is an acceptable fallback. For now: keep a spare UART free and leave room on the enclosure for a port.
- **Ratchets:** repeating each arp note 2–4 times within its step, possibly with a ratchet probability or a per-step ratchet page in the editor.
- **Custom contour mode:** a pattern of ups and downs through the held notes (+1, −1, 0, +2…), up to 16 steps, following whatever chord is played. Set aside for now.

## Open questions

### Hardware and I/O

- [ ] Microcontroller: confirm the Pico 2 (RP2350), or a Teensy if USB host becomes a priority?
- [ ] Ports: one MIDI in or two (for a separate clock source)? MIDI thru? USB MIDI? DIN or TRS jacks?
- [ ] Display: 2.4" IPS LCD (320×240) or 2.7" 256×128 grayscale OLED?

### Interface

- [ ] Panic in play mode: long-press Back is a chord key there, so panic needs another control in play mode.

### Priorities

- [ ] Build order for version 1? (The 4×3 layout already serves both the editor and the chord keys, so this no longer affects the key layout.) Suggestion: 1) core arp played from an external keyboard, 2) the offset/mute editor, 3) Key Chords with the ROOT source for standalone play, 4) the chord sequencer and the rest of the chord system.
