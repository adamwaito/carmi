#pragma once
// The U8g2 font for each UI role (docs/display.md). One table for every
// renderer: softgfx::FbCanvas decodes the data itself, lib/gfx wraps it in
// LovyanGFX's U8g2font.

#include <cstdint>

#include "ui/canvas.h"

namespace carmi::softgfx {

// Raw U8g2 font data (the arrays in u8g2_fonts.c).
const uint8_t* u8g2FontFor(ui::Font f);

}  // namespace carmi::softgfx
