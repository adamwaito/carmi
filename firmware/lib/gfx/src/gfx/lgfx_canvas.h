#pragma once
// ui::Canvas over LovyanGFX: a 320x240 RGB565 sprite in RAM on the device
// (pushed to the LCD with DMA) and in the simulator (pushed to an SDL window).
// Same drawing code and the same U8g2 fonts in both.

#include <LovyanGFX.hpp>

#include "ui/canvas.h"

namespace carmi::gfx {

// U8g2 font for each UI role (docs/display.md).
const lgfx::IFont* fontFor(ui::Font f);

class LgfxCanvas : public ui::Canvas {
 public:
  explicit LgfxCanvas(lgfx::LovyanGFX& g);

  int width() const override { return int(g_.width()); }
  int height() const override { return int(g_.height()); }

  void fill(ui::Color c) override { g_.fillScreen(c); }
  void fillRect(int x, int y, int w, int h, ui::Color c) override { g_.fillRect(x, y, w, h, c); }
  void drawRect(int x, int y, int w, int h, ui::Color c) override { g_.drawRect(x, y, w, h, c); }
  void hline(int x, int y, int w, ui::Color c) override { g_.drawFastHLine(x, y, w, c); }
  void vline(int x, int y, int h, ui::Color c) override { g_.drawFastVLine(x, y, h, c); }
  void pixel(int x, int y, ui::Color c) override { g_.drawPixel(x, y, c); }
  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, ui::Color c) override {
    g_.fillTriangle(x0, y0, x1, y1, x2, y2, c);
  }

  void text(int x, int y, const char* s, ui::Font f, ui::Color c) override;
  int textWidth(const char* s, ui::Font f) override;
  int fontHeight(ui::Font f) override;

  void setClip(int x, int y, int w, int h) override { g_.setClipRect(x, y, w, h); }
  void clearClip() override { g_.clearClipRect(); }

 private:
  lgfx::LovyanGFX& g_;
};

}  // namespace carmi::gfx
