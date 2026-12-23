#include "softgfx/fonts.h"

extern "C" {
extern const uint8_t u8g2_font_10x20_tf[];
extern const uint8_t u8g2_font_9x18B_tf[];
extern const uint8_t u8g2_font_6x13B_tf[];
extern const uint8_t u8g2_font_6x13_tf[];
extern const uint8_t u8g2_font_6x10_tf[];
extern const uint8_t u8g2_font_5x8_tf[];
}

namespace carmi::softgfx {

// docs/display.md suggests 7x13B for rows; at 7 px per character "Note Source"
// doesn't fit the mockup's label column, so rows use 6x13B.
const uint8_t* u8g2FontFor(ui::Font f) {
  switch (f) {
    case ui::Font::TabActive: return u8g2_font_10x20_tf;
    case ui::Font::Tab: return u8g2_font_6x13_tf;
    case ui::Font::Row: return u8g2_font_6x13B_tf;
    case ui::Font::Small: return u8g2_font_5x8_tf;
    case ui::Font::Title: return u8g2_font_6x10_tf;
    case ui::Font::Header: return u8g2_font_5x8_tf;
    case ui::Font::Big: return u8g2_font_9x18B_tf;
    default: return u8g2_font_5x8_tf;
  }
}

}  // namespace carmi::softgfx
