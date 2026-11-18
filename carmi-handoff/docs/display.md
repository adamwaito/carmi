# Display

## Panel

- 320×240, landscape, 16-bit colour, SPI (ST7789 or ILI9341).
- The mockup's canvas is drawn at exactly 320×240 device pixels, so its coordinates carry over 1:1. Use the mockup's "1:1" view to judge real size.
- Black background, behind a smoked acrylic window. Backlight is dimmable (PWM) and dims after idle.

## Layout

From top to bottom on the editor screens:

1. **Header bar:** preset name (with `*` when unsaved), tempo, lane MIDI channels, clock, transport and Hold badges.
2. **Tab row:** `PATCH · ARP · STEPS · VELO · CHORD`. The active tab is large; a muted lane's tab label is struck through. In the menu and sub-screens this row shows the path (e.g. `MENU ▸ SAVE ▸ NAME`).
3. **Body:** parameter rows on the left, visualizer on the right (ARP); full-width visualizers on STEPS, VELO, CHORD.
4. **Hint bar:** 2–4 context hints; shows Shift combinations while Shift is held; can be turned off in Settings.

The play mode screen replaces the tab row with the live parameter strip.

## Fonts: U8g2

All on-screen text uses **U8g2 bitmap fonts**. The mockup uses the VT323 web font only as a stand-in; don't try to bring VT323 to the device.

- Font list: https://github.com/olikraus/u8g2/wiki/fntlistall
- X11 group (the main pick): https://github.com/olikraus/u8g2/wiki/fntgrpx11. These are the classic X11 misc-fixed fonts, marked public domain.
- Alternatives if X11 feels too plain: UW ttyp0 (https://github.com/olikraus/u8g2/wiki/fntgrpttyp0) and Spleen (https://github.com/olikraus/u8g2/wiki/fntgrpspleen).
- Render them through LovyanGFX or Arduino_GFX (both read the U8g2 font format), into the framebuffer.

### Suggested mapping

Sizes are the pixel heights used in the mockup. Check each name against the font list before using it.

| Use | Mockup size | U8g2 font (suggested) |
|---|---|---|
| Active tab | 18 px, black | `u8g2_font_9x18B_tf` (or `u8g2_font_10x20_tf`) |
| Parameter rows, readouts | 13 px, bold | `u8g2_font_7x13B_tf` |
| Visualizer titles | 12 px, bold | `u8g2_font_6x13B_tf` |
| Header bar | 11 px, bold | `u8g2_font_6x13B_tf` or `u8g2_font_6x12_tf` |
| Small text, hints, inactive tabs | 8 px | `u8g2_font_5x8_tf` |
| Shift (secondary) text | 8 px, oblique | `u8g2_font_5x8_tf` in magenta; X11 has no 8 px oblique, so colour carries the meaning (`6x13O` is the nearest oblique) |

- Suffix `_tf` holds the full Latin-1 set (needed for `°`, `ø`, `·`). `_tr` is ASCII only and smaller; use it where the extra glyphs aren't needed.
- Arrows and symbols outside Latin-1 (`▶ ◀ ▲ ▼ ▸ ❚❚ →`) are drawn as small primitives or a tiny custom glyph table, not taken from a font.
- Text that must fit (preset names up to 10 characters plus the `U05-` prefix, chord names, row values) was laid out for these widths; re-check the tight spots (name editor boxes, CHORD cells, play-mode strip) once real fonts are in.

## Colour palette

Every colour has one fixed meaning.

| Token | Hex | RGB565 | Meaning |
|---|---|---|---|
| background | `#000000` (panel) | `0x0000` | Screen background |
| text | `#f2f2f2` | `0xF79E` | Primary text |
| dim | `#8f8997` | `0x8C52` | Secondary text, inactive values |
| cyan | `#5ef2f2` | `0x5F9E` | Selection, focus, cursor; THRU zones |
| magenta | `#e44cf0` | `0xE27E` | Shift layer and secondary values |
| lane A (ARP1) | `#ff5a5a` | `0xFACB` | Lane A, its notes and zones |
| lane B (ARP2) | `#ffd23f` | `0xFE87` | Lane B, its notes and zones |
| root zone | `#7ee08a` | `0x7F11` | ROOT split zones |
| off | `#6e6876` | `0x6B4E` | OFF zones, empty slots |
| grid lines | `#34313a` / `#4a4652` | `0x3187` / `0x4A2A` | Dividers, faint grid |

RGB565 values are rounded; recompute with `((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)` if adjusting. In the mockup the LCD panel colour is `#1d1d21` to show the bezel; on the device the background is true black.
