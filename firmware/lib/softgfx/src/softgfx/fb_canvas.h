#pragma once
// ui::Canvas over a plain RGB565 framebuffer in RAM, with its own U8g2 font
// decoder. No graphics library and no platform headers, so it builds anywhere:
// the JUCE plugin draws the firmware's screen with it, and the native tests can
// check pixels.
//
// Text placement, U8g2 glyph decoding and triangle filling follow LovyanGFX
// (FreeBSD licence, lovyan03/LovyanGFX) so a frame matches the device's.

#include <cstdint>

#include "ui/canvas.h"

namespace carmi::softgfx {

class FbCanvas final : public ui::Canvas {
 public:
  static constexpr int kWidth = 320;
  static constexpr int kHeight = 240;

  FbCanvas();

  int width() const override { return kWidth; }
  int height() const override { return kHeight; }

  void fill(ui::Color c) override;
  void fillRect(int x, int y, int w, int h, ui::Color c) override;
  void drawRect(int x, int y, int w, int h, ui::Color c) override;
  void hline(int x, int y, int w, ui::Color c) override { fillRect(x, y, w, 1, c); }
  void vline(int x, int y, int h, ui::Color c) override { fillRect(x, y, 1, h, c); }
  void pixel(int x, int y, ui::Color c) override { fillRect(x, y, 1, 1, c); }
  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, ui::Color c) override;

  void text(int x, int y, const char* s, ui::Font f, ui::Color c) override;
  int textWidth(const char* s, ui::Font f) override;
  int fontHeight(ui::Font f) override;

  void setClip(int x, int y, int w, int h) override;
  void clearClip() override;

  // Row-major, kWidth x kHeight, RGB565 in native byte order.
  const uint16_t* pixels() const { return px_; }
  uint16_t at(int x, int y) const { return px_[y * kWidth + x]; }

 private:
  void line(int x0, int y0, int x1, int y1, ui::Color c);
  int drawGlyph(const uint8_t* font, int x, int y, uint32_t code, ui::Color c);

  uint16_t px_[kWidth * kHeight];
  int clipL_ = 0, clipT_ = 0, clipR_ = kWidth - 1, clipB_ = kHeight - 1;  // inclusive
};

}  // namespace carmi::softgfx
