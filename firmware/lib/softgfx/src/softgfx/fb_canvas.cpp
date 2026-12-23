#include "softgfx/fb_canvas.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

#include "softgfx/fonts.h"

namespace carmi::softgfx {

namespace {

// --- U8g2 font format ----------------------------------------------------------
// A 23-byte header, then glyphs. Each glyph: encoding, size, then a bit stream
// of width, height, x offset, y offset, advance and run-length coded rows.

struct FontHeader {
  const uint8_t* f;
  uint8_t bits0() const { return f[2]; }
  uint8_t bits1() const { return f[3]; }
  uint8_t bitsW() const { return f[4]; }
  uint8_t bitsH() const { return f[5]; }
  uint8_t bitsX() const { return f[6]; }
  uint8_t bitsY() const { return f[7]; }
  uint8_t bitsDx() const { return f[8]; }
  int maxWidth() const { return int8_t(f[9]); }
  int maxHeight() const { return int8_t(f[10]); }
  int yOffset() const { return int8_t(f[12]); }
  uint16_t posUpperA() const { return uint16_t(f[17] << 8 | f[18]); }
  uint16_t posLowerA() const { return uint16_t(f[19] << 8 | f[20]); }
  uint16_t posUnicode() const { return uint16_t(f[21] << 8 | f[22]); }
  int baseline() const { return maxHeight() + yOffset(); }
};

struct BitReader {
  const uint8_t* p;
  uint8_t bit = 0;

  unsigned get(unsigned cnt) {
    unsigned val = unsigned(*p) >> bit;
    unsigned end = bit + cnt;
    if (end >= 8) {
      end -= 8;
      val |= unsigned(*++p) << (8 - bit);
    }
    bit = uint8_t(end);
    return val & ((1u << cnt) - 1);
  }
  int getSigned(unsigned cnt) { return int(get(cnt)) - (1 << (cnt - 1)); }
};

const uint8_t* findGlyph(const uint8_t* font, uint32_t code) {
  const FontHeader h{font};
  const uint8_t* g = font + 23;
  if (code <= 255) {
    if (code >= 'a') g += h.posLowerA();
    else if (code >= 'A') g += h.posUpperA();
    for (; g[1]; g += g[1])
      if (g[0] == code) return g + 2;
    return nullptr;
  }
  g += h.posUnicode();
  const uint8_t* lut = g;
  uint32_t e;
  do {
    g += (lut[0] << 8) + lut[1];
    e = uint32_t((lut[2] << 8) + lut[3]);
    lut += 4;
  } while (e < code);
  for (; (e = uint32_t((g[0] << 8) + g[1])) != 0; g += g[2])
    if (e == code) return g + 3;
  return nullptr;
}

struct Metric {
  int width, xOffset, advance;
};

bool glyphMetric(const uint8_t* font, uint32_t code, Metric& m) {
  const FontHeader h{font};
  const uint8_t* g = findGlyph(font, code);
  if (!g) {
    m = {h.maxWidth(), 0, h.maxWidth()};
    return false;
  }
  BitReader r{g};
  m.width = int(r.get(h.bitsW()));
  r.get(h.bitsH());
  m.xOffset = r.getSigned(h.bitsX());
  r.getSigned(h.bitsY());
  m.advance = r.getSigned(h.bitsDx());
  return true;
}

// UTF-8 to code points; stops at the first control character (as LovyanGFX does).
template <typename F>
void forEachCode(const char* s, F&& fn) {
  const auto* p = reinterpret_cast<const unsigned char*>(s);
  while (*p) {
    uint32_t c = *p++;
    if (c >= 0xC0) {
      int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
      c &= 0x3F >> extra;
      while (extra-- && (*p & 0xC0) == 0x80) c = (c << 6) | (*p++ & 0x3F);
    } else if (c >= 0x80) {
      continue;  // stray continuation byte
    }
    if (c < 0x20) return;
    if (c >= 0xFE00 && c < 0xFE10) continue;  // variation selectors
    fn(c);
  }
}

}  // namespace

FbCanvas::FbCanvas() { fill(0); }

void FbCanvas::fill(ui::Color c) { std::fill(px_, px_ + kWidth * kHeight, c); }

void FbCanvas::fillRect(int x, int y, int w, int h, ui::Color c) {
  if (w < 0) { x += w + 1; w = -w; }
  if (h < 0) { y += h + 1; h = -h; }
  int x0 = std::max(x, clipL_), y0 = std::max(y, clipT_);
  int x1 = std::min(x + w - 1, clipR_), y1 = std::min(y + h - 1, clipB_);
  for (int yy = y0; yy <= y1; ++yy) std::fill(px_ + yy * kWidth + x0, px_ + yy * kWidth + x1 + 1, c);
}

void FbCanvas::drawRect(int x, int y, int w, int h, ui::Color c) {
  if (w < 0) { x += w + 1; w = -w; }
  if (h < 0) { y += h + 1; h = -h; }
  if (!w || !h) return;
  hline(x, y, w, c);
  if (--h) {
    hline(x, y + h, w, c);
    if (--h) {
      vline(x, y + 1, h, c);
      vline(x + w - 1, y + 1, h, c);
    }
  }
}

void FbCanvas::setClip(int x, int y, int w, int h) {
  clipL_ = std::max(0, x);
  clipT_ = std::max(0, y);
  clipR_ = std::min(kWidth - 1, x + w - 1);
  clipB_ = std::min(kHeight - 1, y + h - 1);
}

void FbCanvas::clearClip() {
  clipL_ = clipT_ = 0;
  clipR_ = kWidth - 1;
  clipB_ = kHeight - 1;
}

void FbCanvas::line(int x0, int y0, int x1, int y1, ui::Color c) {
  const bool steep = std::abs(y1 - y0) > std::abs(x1 - x0);
  if (steep) { std::swap(x0, y0); std::swap(x1, y1); }
  if (x0 > x1) { std::swap(x0, x1); std::swap(y0, y1); }
  const int dx = x1 - x0, dy = std::abs(y1 - y0), ystep = y1 > y0 ? 1 : -1;
  int err = dx >> 1;
  for (int x = x0, y = y0; x <= x1; ++x) {
    steep ? pixel(y, x, c) : pixel(x, y, c);
    if ((err -= dy) < 0) { err += dx; y += ystep; }
  }
}

// LovyanGFX's LGFXBase::fillTriangle.
void FbCanvas::fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, ui::Color c) {
  if (y0 > y1) { std::swap(y0, y1); std::swap(x0, x1); }
  if (y1 > y2) { std::swap(y2, y1); std::swap(x2, x1); }
  if (y0 > y1) { std::swap(y0, y1); std::swap(x0, x1); }

  int a, b;
  if (y0 == y2) {
    a = b = x0;
    if (x1 < a) a = x1; else if (x1 > b) b = x1;
    if (x2 < a) a = x2; else if (x2 > b) b = x2;
    hline(a, y0, b - a + 1, c);
    return;
  }
  if ((x1 - x0) * (y2 - y0) == (x2 - x0) * (y1 - y0)) {
    line(x0, y0, x2, y2, c);
    return;
  }

  int dy1 = y1 - y0, dy2 = y2 - y0;
  const bool change = (x1 - x0) * dy2 > (x2 - x0) * dy1;
  int dx1 = std::abs(x1 - x0), dx2 = std::abs(x2 - x0);
  int xstep1 = x1 < x0 ? -1 : 1, xstep2 = x2 < x0 ? -1 : 1;
  a = b = x0;
  if (change) {
    std::swap(dx1, dx2);
    std::swap(dy1, dy2);
    std::swap(xstep1, xstep2);
  }
  int err1 = (std::max(dx1, dy1) >> 1) + (xstep1 < 0 ? std::min(dx1, dy1) : dx1);
  int err2 = (std::max(dx2, dy2) >> 1) + (xstep2 > 0 ? std::min(dx2, dy2) : dx2);
  if (y0 != y1) {
    do {
      err1 -= dx1;
      while (err1 < 0) { err1 += dy1; a += xstep1; }
      err2 -= dx2;
      while (err2 < 0) { err2 += dy2; b += xstep2; }
      hline(a, y0, b - a + 1, c);
    } while (++y0 < y1);
  }

  if (change) {
    b = x1;
    xstep2 = x2 < x1 ? -1 : 1;
    dx2 = std::abs(x2 - x1);
    dy2 = y2 - y1;
    err2 = (std::max(dx2, dy2) >> 1) + (xstep2 > 0 ? std::min(dx2, dy2) : dx2);
  } else {
    a = x1;
    dx1 = std::abs(x2 - x1);
    dy1 = y2 - y1;
    xstep1 = x2 < x1 ? -1 : 1;
    err1 = (std::max(dx1, dy1) >> 1) + (xstep1 < 0 ? std::min(dx1, dy1) : dx1);
  }
  do {
    err1 -= dx1;
    while (err1 < 0) { err1 += dy1; if ((a += xstep1) == x2) break; }
    err2 -= dx2;
    while (err2 < 0) { err2 += dy2; if ((b += xstep2) == x2) break; }
    hline(a, y0, b - a + 1, c);
  } while (++y0 <= y2);
}

// --- text ----------------------------------------------------------------------

int FbCanvas::fontHeight(ui::Font f) { return FontHeader{u8g2FontFor(f)}.maxHeight(); }

// LovyanGFX's text_width: the right edge of the last glyph's ink or advance.
int FbCanvas::textWidth(const char* s, ui::Font f) {
  if (!s || !*s) return 0;
  const uint8_t* font = u8g2FontFor(f);
  int left = 0, right = 0;
  forEachCode(s, [&](uint32_t code) {
    Metric m;
    if (!glyphMetric(font, code, m)) glyphMetric(font, 0, m);
    if (left == 0 && right == 0 && m.xOffset < 0) left = right = -m.xOffset;
    right = left + std::max(m.advance, m.width + m.xOffset);
    left += m.advance;
  });
  return right;
}

void FbCanvas::text(int x, int y, const char* s, ui::Font f, ui::Color c) {
  if (!s || !*s) return;
  const uint8_t* font = u8g2FontFor(f);
  // A first glyph that hangs left of the origin is shifted right, as LovyanGFX does.
  int sumX = 0;
  bool first = true;
  forEachCode(s, [&](uint32_t code) {
    if (first) {
      Metric m;
      if (!glyphMetric(font, code, m)) glyphMetric(font, 0, m);
      if (m.xOffset < 0) sumX = -m.xOffset;
      first = false;
    }
    sumX += drawGlyph(font, x + sumX, y, code, c);
  });
}

// Draws one glyph with its character cell's top-left at (x, y); returns the advance.
int FbCanvas::drawGlyph(const uint8_t* font, int x, int y, uint32_t code, ui::Color c) {
  const FontHeader h{font};
  const uint8_t* g = findGlyph(font, code);
  if (!g && code != 0) g = findGlyph(font, 0);
  if (!g) {
    // Missing glyph: an outlined box, like LovyanGFX's drawCharDummy.
    const int w = h.maxWidth(), ht = h.maxHeight();
    if (w > 2 && ht > 2) drawRect(x + 1, y + 1, w - 2, ht - 2, c);
    return w;
  }
  BitReader r{g};
  const unsigned w = r.get(h.bitsW());
  const unsigned gh = r.get(h.bitsH());
  const int xoff = r.getSigned(h.bitsX());
  const int gy = r.getSigned(h.bitsY());
  const int advance = r.getSigned(h.bitsDx());
  if (w == 0) return advance;

  const int left = x + xoff;
  const int top = y + h.baseline() - gy - int(gh);
  unsigned lx = 0, ly = 0;
  do {
    const unsigned run[2] = {r.get(h.bits0()), r.get(h.bits1())};
    bool ink = false;
    do {
      unsigned length = run[ink];
      while (length) {
        const unsigned len = std::min(length, w - lx);
        length -= len;
        if (ink) hline(left + int(lx), top + int(ly), int(len), c);
        lx += len;
        if (lx == w) { lx = 0; ++ly; }
      }
      ink = !ink;
    } while (ink || r.get(1));
  } while (ly < gh);
  return advance;
}

}  // namespace carmi::softgfx
