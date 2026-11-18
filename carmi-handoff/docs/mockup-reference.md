# Mockup reference

`docs/mockup/carmi-mockup.html` is a single-file HTML/JS prototype of every screen. Open it in a browser and drive it with the on-screen keypad or the computer keyboard (shortcuts are listed on the page). The canvas is 320×240, the device's resolution.

Its JavaScript is the best reference for intended behaviour after the spec, but it was written to *show* the screens, not to make sound. Treat it as a sketch of the logic: port the ideas, not the code, and write tests against the spec.

Line numbers are approximate.

## Data model (≈ lines 230–300)

| Name | What it holds |
|---|---|
| `SCALES` | Scale interval tables (MAJOR, MINOR, DORIAN, MIXOLYD). Firmware will want more. |
| `SPB` | Steps per bar for each rate: `1/4`=4, `1/8`=8, `1/8T`=12, `1/16`=16, `1/16T`=24, `1/32`=32. |
| `SHORT` | Mode → short name used in auto preset names (`UpDown`, `PinkyUp`…). |
| `P` | ARP tab rows: each parameter, its range or options, and its Shift secondary (`sec`). This is effectively the per-lane parameter list. |
| `DEF`, `lanes[0..1]` | Per-lane defaults and the two demo lanes, including `steps` (16 × `{off, prob, mute}`), `len` (0 = LINK), `vels` (16 × `{lvl: N/A/G/F, fine}`) and `chain` (4 × `{mode, rep}`). |
| `S` | Global UI and patch state: current lane/tab/selection, accent (115) and ghost (45) levels, chords (`mode`, `count`, `keys[8]`, `seq[8]`), `patch` (tempo, key, scale, lane channels, split zones), settings, menu state. |
| `DESTS`, `ZCOL` | Split zone destinations (ARP1, ARP2, THRU, ROOT, OFF) and their colours. |
| `SHAPES`, `IVNAMES` | Chord shapes as scale-degree stacks; interval-set → chord-suffix table used to name custom chords. |
| `SLOTS`, `CHARSET` | 32 preset slots; the name editor's character set. |
| `KEYS`, `CHORD_ORDER` | Physical key layout and which keys are chord keys I–VIII in play mode. |

## Engine logic → `lib/engine`

| Function | Purpose |
|---|---|
| `chordNotes`, `quality`, `roman`, `chordName` | Diatonic triad on a scale degree; its quality, roman numeral and name. |
| `rootNote`, `cellNotes`, `cellName`, `cellRoman` | Notes, name and numeral for a CHORD cell (shape or custom chord, or single note in Key Notes). |
| `ivName` | Name a custom chord from its intervals (`*` when unrecognised). |
| `seqSlot`, `seqTotal` | Which chord-sequencer slot is playing; slot lengths are in 16ths of a bar. |
| `source(L)` | Note source for a lane (CHORDS / INPUT / OFF) and the label shown on screen. |
| `scaleShift` | Move a note by N scale degrees (used for Distance in SCALE mode). |
| `pool(L, notes)` | Expand held notes across Range in the chosen direction (UP / DOWN / BOTH) by Distance. |
| `sequence(L, notes)` | Order the pool for each mode, including CHAIN (slots × repeats). |
| `velFor` | Lane velocity mode (FIXED, ACCENT, RANDOM, AS PLAYED) with Amount. |
| `dur`, `gateFrac`, `barSec` | Step length (synced or FREE ms) and gate length (%, FIXED ms, LEGATO). |
| `swOff` | Swing offset per step for the 16th or 8th grid; no swing on triplet rates. |
| `retrigIv` | Retrigger interval in steps for the BEAT options. |
| `edLen`, `edIdx` | Step editor length (LINK follows the arp cycle) and which editor step applies, honouring retrigger scope. |
| `noteFinder()` | Per step: pick the arp note, apply the editor's offset, mute and probability, and the VELO page's accent/ghost/fine level over the lane velocity. |

## UI logic → `lib/ui`

| Function | Purpose |
|---|---|
| `draw`, `drawPatch`, `drawSteps`, `drawVelo`, `drawChord`, `drawPlay` | Main screens. |
| `drawChain`, `drawPool`, `drawRoll` | Chain editor, chord pool browser, custom chord piano roll. |
| `drawMenu`, `drawSave`, `drawName`, `drawLoad`, `drawSettings`, `drawConfirm`, `drawSub` | Menu screens and the confirm dialog. |
| `press`, `knobClick`, `enc` | Top-level key, encoder click and encoder turn handling (mode, Shift and long-press logic live here). |
| `stepsKey`, `veloKey`, `fineVel`, `fillVel`, `chordKey`, `menuKey`, `subKey`, `subEnc` | Per-screen key handling. |
| `editRow`, `moveRow`, `setV` | ARP/PATCH row selection and value editing (primary and Shift secondary). |
| `liveSpec`, `liveText` | Play mode live parameter strip (two sets: normal and Shift). |
| `doSave`, `doLoad`, `snap`, `restore`, `openName`, `finishName` | Save/load, revert snapshot, auto-name logic. |
| `render` | The DOM side panel (not needed on the device). |

## What the mockup fakes

Port the intent from the spec, not these shortcuts:

- **Timing** comes from `performance.now()` against a looping two-bar preview, not a clock; there is no MIDI clock, no external sync, and no real transport.
- **Input notes:** INPUT lanes and the PREVIEW source play a fixed C major triad. There is no MIDI input, held-note list, Hold/latch logic, or keyboard split routing.
- **PLAYED** mode uses a fixed order instead of the real order notes were pressed.
- **AS PLAYED** velocity is a made-up pattern.
- **Note tracking** across lanes and Thru zones is not modelled.
- **Audio** is a WebAudio blip for feedback only.
- **Saving** is in memory; there's no file format, versioning or autosave.
- **Scales:** only four.
- **RANDOM** mode and probability use a seeded hash per step so the preview is stable; the device should use a seeded RNG advanced per step.
