#include "ui/draw.h"

#include <cstdio>
#include <cstring>

namespace carmi::ui {

Color mix(Color bg, Color fg, uint8_t a) {
  auto ch = [&](int shift, int mask) {
    const int b = (bg >> shift) & mask, f = (fg >> shift) & mask;
    return ((b * (255 - a) + f * a + 127) / 255) & mask;
  };
  return Color((ch(11, 0x1F) << 11) | (ch(5, 0x3F) << 5) | ch(0, 0x1F));
}

namespace {

enum class Arrow : uint8_t { None, Up, Down, Left, Right, Small };

// UTF-8 sequences for the arrows (all are E2 96 xx / E2 97 80).
Arrow arrowAt(const char* s) {
  const auto* u = reinterpret_cast<const unsigned char*>(s);
  if (u[0] != 0xE2) return Arrow::None;
  if (u[1] == 0x96) {
    switch (u[2]) {
      case 0xB2: return Arrow::Up;     // ▲
      case 0xBC: return Arrow::Down;   // ▼
      case 0xB6: return Arrow::Right;  // ▶
      case 0xB8: return Arrow::Small;  // ▸
      default: return Arrow::None;
    }
  }
  if (u[1] == 0x97 && u[2] == 0x80) return Arrow::Left;  // ◀
  return Arrow::None;
}

int arrowSize(Canvas& c, Font f) {
  const int h = c.fontHeight(f);
  const int s = (h * 2 + 2) / 5;
  return s < 2 ? 2 : s;
}

int arrowWidth(Canvas& c, Font f, Arrow a) {
  const int s = arrowSize(c, f);
  return (a == Arrow::Up || a == Arrow::Down) ? 2 * s + 2 : s + 2;
}

void drawArrow(Canvas& c, int x, int y, Font f, Arrow a, Color col) {
  const int s = arrowSize(c, f);
  const int h = c.fontHeight(f);
  const int cy = y + h / 2;
  switch (a) {
    case Arrow::Up:
      c.fillTriangle(x, cy + s / 2, x + 2 * s, cy + s / 2, x + s, cy - s / 2 - 1, col);
      break;
    case Arrow::Down:
      c.fillTriangle(x, cy - s / 2, x + 2 * s, cy - s / 2, x + s, cy + s / 2 + 1, col);
      break;
    case Arrow::Left:
      c.fillTriangle(x + s, cy - s, x + s, cy + s, x, cy, col);
      break;
    case Arrow::Right:
      c.fillTriangle(x, cy - s, x, cy + s, x + s, cy, col);
      break;
    case Arrow::Small: {
      const int t = s > 2 ? s - 1 : s;
      c.fillTriangle(x, cy - t, x, cy + t, x + t, cy, col);
      break;
    }
    default:
      break;
  }
}

// Walk `s`, calling seg(text) for plain runs and arr(arrow) for arrows.
template <typename Seg, typename Arr>
void walk(const char* s, Seg seg, Arr arr) {
  char buf[96];
  size_t n = 0;
  while (*s) {
    const Arrow a = arrowAt(s);
    if (a != Arrow::None) {
      if (n) {
        buf[n] = 0;
        seg(buf);
        n = 0;
      }
      arr(a);
      s += 3;
      continue;
    }
    if (n + 1 < sizeof buf) buf[n++] = *s;
    ++s;
  }
  if (n) {
    buf[n] = 0;
    seg(buf);
  }
}

}  // namespace

int richWidth(Canvas& c, const char* s, Font f) {
  int w = 0;
  walk(s, [&](const char* t) { w += c.textWidth(t, f); }, [&](Arrow a) { w += arrowWidth(c, f, a); });
  return w;
}

int richText(Canvas& c, int x, int y, const char* s, Font f, Color col, Align align) {
  if (align != Align::Left) {
    const int w = richWidth(c, s, f);
    x -= align == Align::Center ? w / 2 : w;
  }
  walk(
      s,
      [&](const char* t) {
        c.text(x, y, t, f, col);
        x += c.textWidth(t, f);
      },
      [&](Arrow a) {
        drawArrow(c, x, y, f, a, col);
        x += arrowWidth(c, f, a);
      });
  return x;
}

void dashedVline(Canvas& c, int x, int y, int h, int on, int off, Color col) {
  for (int i = 0; i < h; i += on + off) c.vline(x, y + i, (i + on > h) ? h - i : on, col);
}

void noteName(int note, char* buf, int n) {
  static const char* const names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  const int pc = ((note % 12) + 12) % 12;
  const int oct = (note - pc) / 12 - 1;
  snprintf(buf, size_t(n), "%s%d", names[pc], oct);
}

}  // namespace carmi::ui
