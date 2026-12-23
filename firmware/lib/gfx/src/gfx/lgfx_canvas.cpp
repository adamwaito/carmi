#include "gfx/lgfx_canvas.h"

#include "softgfx/fonts.h"

namespace carmi::gfx {

namespace {

// One LovyanGFX wrapper per UI role, over the shared table in softgfx/fonts.cpp.
struct Fonts {
  lgfx::U8g2font f[size_t(ui::Font::Count)] = {
      lgfx::U8g2font(softgfx::u8g2FontFor(ui::Font::TabActive)),
      lgfx::U8g2font(softgfx::u8g2FontFor(ui::Font::Tab)),
      lgfx::U8g2font(softgfx::u8g2FontFor(ui::Font::Row)),
      lgfx::U8g2font(softgfx::u8g2FontFor(ui::Font::Small)),
      lgfx::U8g2font(softgfx::u8g2FontFor(ui::Font::Title)),
      lgfx::U8g2font(softgfx::u8g2FontFor(ui::Font::Header)),
      lgfx::U8g2font(softgfx::u8g2FontFor(ui::Font::Big)),
  };
};

}  // namespace

const lgfx::IFont* fontFor(ui::Font f) {
  static const Fonts fonts;
  const size_t i = size_t(f) < size_t(ui::Font::Count) ? size_t(f) : size_t(ui::Font::Small);
  return &fonts.f[i];
}

LgfxCanvas::LgfxCanvas(lgfx::LovyanGFX& g) : g_(g) {
  g_.setTextDatum(lgfx::textdatum_t::top_left);
  g_.setTextWrap(false);
}

void LgfxCanvas::text(int x, int y, const char* s, ui::Font f, ui::Color c) {
  g_.setFont(fontFor(f));
  g_.setTextColor(c);
  g_.drawString(s, x, y);
}

int LgfxCanvas::textWidth(const char* s, ui::Font f) { return int(g_.textWidth(s, fontFor(f))); }

int LgfxCanvas::fontHeight(ui::Font f) { return int(g_.fontHeight(fontFor(f))); }

}  // namespace carmi::gfx
