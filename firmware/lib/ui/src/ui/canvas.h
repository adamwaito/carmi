#pragma once
// What the UI draws on. Implemented over LovyanGFX (lib/gfx) for both the
// device framebuffer and the desktop simulator, and by a recording fake in tests.

#include <cstdint>

namespace carmi::ui {

using Color = uint16_t;  // RGB565

constexpr Color rgb(uint8_t r, uint8_t g, uint8_t b) {
  return Color(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// `fg` over `bg` at `alpha` (0 = bg, 255 = fg).
Color mix(Color bg, Color fg, uint8_t alpha);
// `c` over the black panel background.
inline Color fade(Color c, uint8_t alpha) { return mix(0, c, alpha); }

// Font roles; lib/gfx maps each to a U8g2 font (see docs/display.md).
enum class Font : uint8_t { TabActive, Tab, Row, Small, Title, Header, Big, Count };

class Canvas {
 public:
  virtual int width() const = 0;
  virtual int height() const = 0;

  virtual void fill(Color c) = 0;
  virtual void fillRect(int x, int y, int w, int h, Color c) = 0;
  virtual void drawRect(int x, int y, int w, int h, Color c) = 0;
  virtual void hline(int x, int y, int w, Color c) = 0;
  virtual void vline(int x, int y, int h, Color c) = 0;
  virtual void pixel(int x, int y, Color c) = 0;
  virtual void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, Color c) = 0;

  // Text with its top-left corner at (x, y). UTF-8; Latin-1 glyphs only.
  virtual void text(int x, int y, const char* s, Font f, Color c) = 0;
  virtual int textWidth(const char* s, Font f) = 0;
  virtual int fontHeight(Font f) = 0;

  virtual void setClip(int x, int y, int w, int h) = 0;
  virtual void clearClip() = 0;

 protected:
  ~Canvas() = default;
};

}  // namespace carmi::ui
