#include "ui/app.h"

#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "engine/arp_modes.h"
#include "engine/rng.h"
#include "ui/draw.h"
#include "ui/palette.h"

namespace carmi::ui {

namespace {

// Screen geometry in device pixels (the mockup's 2x layout, halved).
constexpr int kHeaderH = 19;
constexpr int kTabLineY = 45;
constexpr int kBodyY = 52;
constexpr int kBodyH = 161;
constexpr int kListX = 10, kListW = 159;
constexpr int kRowY = kBodyY + 5, kRowH = 14;
constexpr int kVizX = 176, kVizW = 134;
constexpr int kHintY = 219;

constexpr int kRowCount = int(ArpRow::Count);

const char* const kTabNames[] = {"PATCH", "ARP", "STEPS", "VELO", "CHORD"};

const Color kTabText = rgb(0xef, 0xec, 0xf2);
const Color kHintText = rgb(0xf2, 0xef, 0xf5);

int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

}  // namespace

// --- keys --------------------------------------------------------------------

const char* keyName(Key k) {
  static const char* const t[] = {"MODE", "HOLD", "PLAY", "SHIFT", "BACK", "UP",
                                  "OK",   "PAGE", "LEFT", "DOWN",  "RIGHT", "MENU"};
  static_assert(sizeof(t) / sizeof(t[0]) == size_t(Key::Count), "key names");
  return size_t(k) < size_t(Key::Count) ? t[size_t(k)] : "?";
}

bool parseKey(const char* s, Key& k) {
  for (int i = 0; i < int(Key::Count); ++i) {
    if (strcmp(s, keyName(Key(i))) == 0) {
      k = Key(i);
      return true;
    }
  }
  return false;
}

// --- App -----------------------------------------------------------------------

App::App(const AppInit& init) : keyScale_(init.keyScale) {
  lanes_[0] = init.lanes[0];
  lanes_[1] = init.lanes[1];
  snap_.tempo = init.tempo;
}

void App::setSnapshot(const EngineSnapshot& s) {
  const bool changed = s.playing != snap_.playing || s.tick != snap_.tick || s.tempo != snap_.tempo ||
                       s.lanes[0].heldCount != snap_.lanes[0].heldCount ||
                       s.lanes[1].heldCount != snap_.lanes[1].heldCount ||
                       s.lanes[0].position != snap_.lanes[0].position ||
                       s.lanes[1].position != snap_.lanes[1].position;
  snap_ = s;
  if (changed) dirty_ = true;
}

bool App::needsRedraw(uint64_t nowUs) const { return dirty_ || (toastUntilUs_ && nowUs >= toastUntilUs_); }

void App::showToast(const char* msg, uint64_t nowUs) {
  snprintf(toast_, sizeof toast_, "%s", msg);
  toastUntilUs_ = nowUs + kToastUs;
  dirty_ = true;
}

void App::sendLane() { out_.push(EngineCommand::setLane(uint8_t(lane_), lanes_[lane_])); }

void App::editRow(int dir, bool secondary, bool coarse) {
  if (tab_ != Tab::Arp) return;
  const ArpRow r = ArpRow(sel_);
  LaneParams& p = lanes_[lane_];
  const bool changed = secondary ? editSecondary(r, p, dir) : editPrimary(r, p, dir, coarse);
  if (changed) {
    sendLane();
    dirty_ = true;
  }
}

void App::handle(const InputEvent& e, uint64_t nowUs) {
  switch (e.type) {
    case InputEvent::Type::KeyDown:
      if (e.key == Key::Shift) {
        if (e.repeat) return;
        shiftHeld_ = true;
        shiftUsed_ = false;
        dirty_ = true;
        return;
      }
      if (e.key == Key::Back && !e.repeat) {
        backDown_ = true;
        backLongFired_ = false;
        backDownUs_ = nowUs;
      }
      press(e.key, e.repeat, nowUs);
      return;

    case InputEvent::Type::KeyUp:
      if (e.key == Key::Shift) {
        shiftHeld_ = false;
        // A tap (Shift alone) latches Shift for the next key, as in the mockup.
        if (!shiftUsed_) shiftLatched_ = !shiftLatched_;
        dirty_ = true;
      } else if (e.key == Key::Back) {
        backDown_ = false;
      }
      return;

    case InputEvent::Type::Turn: {
      const bool sh = shift();
      if (encDown_) encTurned_ = true;
      if (shiftHeld_) shiftUsed_ = true;
      shiftLatched_ = false;
      const int steps = e.delta;
      const int dir = steps > 0 ? 1 : -1;
      for (int i = 0; i < (steps > 0 ? steps : -steps); ++i) editRow(dir, sh, encDown_ && !sh);
      dirty_ = true;
      return;
    }

    case InputEvent::Type::EncoderDown:
      encDown_ = true;
      encTurned_ = false;
      return;

    case InputEvent::Type::EncoderUp:
      // A click without turning is OK.
      if (encDown_ && !encTurned_) press(Key::Ok, false, nowUs);
      encDown_ = false;
      return;
  }
}

void App::press(Key k, bool repeat, uint64_t nowUs) {
  const bool sh = shift();
  if (shiftHeld_) shiftUsed_ = true;
  shiftLatched_ = false;

  // Only the arrows auto-repeat.
  const bool arrow = k == Key::Up || k == Key::Down || k == Key::Left || k == Key::Right;
  if (repeat && !arrow) return;

  dirty_ = true;
  switch (k) {
    case Key::Mode:
      if (sh) {
        lane_ = 1 - lane_;
        showToast(lane_ == 0 ? "ARP1" : "ARP2", nowUs);
      } else {
        showToast("PLAY MODE: NOT BUILT", nowUs);
      }
      break;
    case Key::Hold:
      showToast(sh ? "MUTE: NOT BUILT" : "HOLD: NOT BUILT", nowUs);
      break;
    case Key::Play:
      if (sh) {
        showToast("REC: NOT BUILT", nowUs);
      } else {
        out_.push(EngineCommand::simple(snap_.playing ? EngineCommand::Type::Stop : EngineCommand::Type::Start));
        snap_.playing = !snap_.playing;  // until the next snapshot confirms it
      }
      break;
    case Key::Back:
      if (tab_ != Tab::Patch) tab_ = Tab(int(tab_) - 1);
      break;
    case Key::Page:
      if (int(tab_) < int(Tab::Count) - 1) tab_ = Tab(int(tab_) + 1);
      break;
    case Key::Up:
      if (tab_ == Tab::Arp) sel_ = (sel_ + kRowCount - 1) % kRowCount;
      break;
    case Key::Down:
      if (tab_ == Tab::Arp) sel_ = (sel_ + 1) % kRowCount;
      break;
    case Key::Left:
      editRow(-1, sh, false);
      break;
    case Key::Right:
      editRow(1, sh, false);
      break;
    case Key::Ok:
      if (sh) showToast("SAVE: NOT BUILT", nowUs);
      break;
    case Key::Menu:
      showToast("MENU: NOT BUILT", nowUs);
      break;
    default:
      break;
  }
}

void App::update(uint64_t nowUs) {
  if (backDown_ && !backLongFired_ && nowUs - backDownUs_ >= kLongPressUs) {
    backLongFired_ = true;
    out_.push(EngineCommand::simple(EngineCommand::Type::Panic));
    showToast("PANIC", nowUs);
  }
  if (toastUntilUs_ && nowUs >= toastUntilUs_) {
    toastUntilUs_ = 0;
    toast_[0] = 0;
    dirty_ = true;
  }
  if (snap_.playing) dirty_ = true;  // playhead
}

// --- drawing ---------------------------------------------------------------------

void App::draw(Canvas& c, uint64_t nowUs) {
  c.fill(pal::bg);
  drawHeader(c);
  drawTabs(c);
  drawShiftBadge(c);
  if (tab_ == Tab::Arp) {
    drawArpList(c);
    drawPreview(c);
  } else {
    drawPlaceholder(c);
  }
  drawHints(c);
  drawToast(c, nowUs);
  dirty_ = false;
}

void App::drawHeader(Canvas& c) {
  c.fillRect(0, 0, kWidth, kHeaderH, pal::header);
  const Font f = Font::Header;
  const int ty = (kHeaderH - c.fontHeight(f)) / 2;

  char file[32], midi[4], tempo[8];
  snprintf(file, sizeof file, "FILE: U01-%s", modeShortName(lanes_[0].mode));
  snprintf(midi, sizeof midi, "%02u", unsigned(lanes_[lane_].channel + 1));
  const unsigned t = snap_.tempo;
  if (t % 10)
    snprintf(tempo, sizeof tempo, "%u.%u", t / 10, t % 10);
  else
    snprintf(tempo, sizeof tempo, "%u", t / 10);

  struct Pair {
    const char* label;
    const char* value;
  } pairs[] = {{"MIDI:", midi}, {"TEMPO:", tempo}, {"CLOCK:", "INT"}, {"TRNSPT:", snap_.playing ? "PLAY" : "STOP"}};

  const int fileW = c.textWidth(file, f) + 8;
  const int badgeW = c.textWidth("HOLD", f) + 6;
  int total = fileW + badgeW;
  for (const Pair& p : pairs) total += c.textWidth(p.label, f) + c.textWidth(p.value, f);
  const int left = 4, right = kWidth - 6;
  const int gap = (right - left - total) / 5;

  int x = left;
  c.drawRect(x, 3, fileW, kHeaderH - 6, pal::cyan);
  c.text(x + 4, ty, file, f, pal::cyan);
  x += fileW + gap;
  for (const Pair& p : pairs) {
    c.text(x, ty, p.label, f, pal::text);
    x += c.textWidth(p.label, f);
    c.text(x, ty, p.value, f, pal::magenta);
    x += c.textWidth(p.value, f) + gap;
  }
  x = right - badgeW;
  c.drawRect(x, 3, badgeW, kHeaderH - 6, pal::white);
  c.text(x + 3, ty, "HOLD", f, pal::white);
}

void App::drawTabs(Canvas& c) {
  c.hline(0, kTabLineY, kWidth, pal::white);
  int x = 4;
  for (int i = 0; i < int(Tab::Count); ++i) {
    const bool active = i == int(tab_);
    const Font f = active ? Font::TabActive : Font::Tab;
    char name[8];
    if (i == int(Tab::Arp))
      snprintf(name, sizeof name, "%s", lane_ == 0 ? "ARP1" : "ARP2");
    else
      snprintf(name, sizeof name, "%s", kTabNames[i]);
    const int w = c.textWidth(name, f) + 12;
    const int h = active ? 21 : 16;
    const int y = kTabLineY - h;
    if (active) c.fillRect(x, y, w, h + 1, pal::bg);  // covers the line under it
    c.hline(x, y, w, pal::white);
    c.vline(x, y, h + (active ? 1 : 0), pal::white);
    c.vline(x + w - 1, y, h + (active ? 1 : 0), pal::white);
    const Color col = i == int(Tab::Arp) ? pal::lane(lane_) : (active ? pal::white : kTabText);
    c.text(x + 6, y + (h - c.fontHeight(f)) / 2 + 1, name, f, col);
    x += w - 1;
  }
}

void App::drawShiftBadge(Canvas& c) {
  const Font f = Font::Small;
  const int w = c.textWidth("SHIFT", f) + 6, h = 11;
  const int x = kWidth - 7 - w, y = 29;
  char sec[16];
  const bool hasSec = tab_ == Tab::Arp && rowSecondary(ArpRow(sel_), lanes_[lane_], sec, sizeof sec, nullptr);
  if (shift()) {
    c.fillRect(x, y, w, h, pal::white);
    c.text(x + 3, y + (h - c.fontHeight(f)) / 2, "SHIFT", f, pal::selText);
  } else {
    const Color col = hasSec ? pal::white : fade(pal::white, 102);
    c.drawRect(x, y, w, h, col);
    c.text(x + 3, y + (h - c.fontHeight(f)) / 2, "SHIFT", f, col);
  }
}

void App::drawArpList(Canvas& c) {
  const Font f = Font::Row;
  const int fh = c.fontHeight(f);
  int labelW = 0;
  for (int i = 0; i < kRowCount; ++i) {
    const int w = c.textWidth(rowLabel(ArpRow(i)), f);
    if (w > labelW) labelW = w;
  }
  labelW += 5;

  const LaneParams& p = lanes_[lane_];
  const bool sh = shift();
  for (int i = 0; i < kRowCount; ++i) {
    const ArpRow r = ArpRow(i);
    const int y = kRowY + i * kRowH;
    const bool sel = i == sel_;
    char value[16], sec[16];
    rowValue(r, p, value, sizeof value);
    const bool hasSec = rowSecondary(r, p, sec, sizeof sec, nullptr);

    Color rowBg = sel ? pal::selRow : pal::bg;
    Color labelCol = sel ? pal::selText : pal::text;
    Color valueCol = sel ? pal::magenta : pal::text;
    Color secCol = sel ? pal::selSecondary : pal::dim;
    if (!rowBuilt(r)) valueCol = sel ? pal::selSecondary : pal::dim;
    uint8_t rowAlpha = 255;
    if (sh) {
      if (hasSec) {
        valueCol = mix(rowBg, valueCol, 115);
        secCol = sel ? pal::magenta : pal::cyan;
      } else {
        rowAlpha = 82;
      }
    }
    if (rowAlpha != 255) {
      rowBg = mix(pal::bg, rowBg, rowAlpha);
      labelCol = mix(pal::bg, labelCol, rowAlpha);
      valueCol = mix(pal::bg, valueCol, rowAlpha);
    }

    if (rowBg != pal::bg) c.fillRect(kListX, y, kListW, kRowH, rowBg);
    const int ty = y + (kRowH - fh) / 2;
    c.text(kListX + 5, ty, rowLabel(r), f, labelCol);
    c.text(kListX + 5 + labelW, ty, value, f, valueCol);
    if (hasSec) {
      const Font sf = Font::Small;
      const int sw = c.textWidth(sec, sf);
      c.text(kListX + kListW - 4 - sw, y + (kRowH - c.fontHeight(sf)) / 2, sec, sf,
             rowAlpha != 255 ? mix(pal::bg, secCol, rowAlpha) : secCol);
    }
  }
}

void App::drawPreview(Canvas& c) {
  const int vx = kVizX, vy = kBodyY, VW = kVizW, VH = kBodyH;
  const int pL = 15, pR = 5, pT = 18, pB = 7;
  const int gw = VW - pL - pR, gh = VH - pT - pB;
  const LaneParams& L = lanes_[lane_];
  const LaneSnapshot& ls = snap_.lanes[lane_];

  if (L.source == NoteSource::Off) {
    richText(c, vx + VW / 2, vy + VH / 2 - c.fontHeight(Font::Big) / 2, "LANE OFF", Font::Big, pal::dim, Align::Center);
    return;
  }

  // What the lane would play: the held notes, or a preview chord (I in the key).
  NoteVel src[kMaxHeld];
  size_t n = 0;
  const bool held = L.source == NoteSource::Input && ls.heldCount > 0;
  if (held) {
    for (size_t i = 0; i < ls.heldCount && i < kMaxHeld; ++i) src[n++] = ls.held[i];
  } else {
    const int rootNote = 60 + keyScale_.key;
    for (int d : {0, 2, 4}) src[n++] = NoteVel{uint8_t(shiftByDegrees(rootNote, d, keyScale_)), 100};
  }

  // Title: source and notes.
  {
    char title[64];
    int k = snprintf(title, sizeof title, "%s \xC2\xB7", held ? "HELD" : "PREVIEW");
    for (size_t i = 0; i < n && k < int(sizeof title) - 6; ++i) {
      char nn[6];
      noteName(src[i].note, nn, sizeof nn);
      k += snprintf(title + k, sizeof title - size_t(k), " %s", nn);
    }
    c.setClip(vx, vy, VW, pT - 4);
    c.text(vx + 4, vy + 3, title, Font::Title, held ? pal::cyan : fade(pal::cyan, 170));
    c.clearClip();
  }

  NoteVel seq[kMaxSequence];
  const size_t len = buildSequence(src, n, L, keyScale_, seq);
  if (len == 0) {
    richText(c, vx + VW / 2, vy + VH / 2, "OUT OF RANGE", Font::Small, pal::dim, Align::Center);
    return;
  }

  // Pitch axis.
  int lo = 127, hi = 0;
  for (size_t i = 0; i < len; ++i) {
    if (seq[i].note < lo) lo = seq[i].note;
    if (seq[i].note > hi) hi = seq[i].note;
  }
  lo -= 2;
  hi += 2;
  if (hi - lo < 14) {
    const int m = (hi + lo) / 2;
    lo = m - 7;
    hi = lo + 14;
  }
  const float rowH = float(gh) / float(hi - lo + 1);
  const int bh = clampi(int(rowH * 0.86f + 0.5f), 3, 13);
  auto yOf = [&](int note) { return vy + int(pT + (hi - note) * rowH + (rowH - bh) / 2 + 0.5f); };

  for (int m = ((lo + 11) / 12) * 12; m <= hi; m += 12) {
    const int y = vy + int(pT + (hi - m) * rowH + rowH / 2 + 0.5f);
    c.hline(vx + pL, y, gw, pal::octaveLine);
    char nn[6];
    noteName(m, nn, sizeof nn);
    c.text(vx + 1, y - c.fontHeight(Font::Small) / 2, nn, Font::Small, pal::axisLabel);
  }

  // Time axis: two bars at the patch tempo.
  const bool free = L.rateSync == RateSync::Free;
  const float barMs = 2400000.0f / float(snap_.tempo ? snap_.tempo : 1200);
  const float windowMs = 2 * barMs;
  const uint8_t spb = stepsPerBar(L.rate);
  const float stepMs = free ? float(L.rateMs) : barMs / spb;
  const int N = free ? int(windowMs / stepMs) + 1 : spb * 2;

  if (!free) {
    for (int q = 0; q <= 8; ++q) {
      const int x = vx + pL + gw * q / 8;
      c.vline(x, vy + pT - 4, gh + 4, q % 4 == 0 ? pal::gridStrong : pal::gridFaint);
    }
    for (int i = 0; i < N; ++i) {
      const int x = vx + pL + i * gw / N;
      c.vline(x, vy + VH - pB + 2, (i % (spb / 4 ? spb / 4 : 1)) == 0 ? 3 : 2, pal::gridStrong);
    }
  } else {
    for (float t = 0; t <= windowMs; t += 500.0f) {
      const int x = vx + pL + int(t / windowMs * gw);
      c.vline(x, vy + pT - 4, gh + 4, int(t) % 2000 == 0 ? rgb(0x3a, 0x37, 0x40) : rgb(0x26, 0x24, 0x2b));
    }
  }

  // Which step is playing, and how pattern positions map onto the window.
  const uint32_t tps = ticksPerStep(L.rate);
  const long cur = (!free && snap_.playing) ? long(snap_.tick / tps) : -1;
  const long base = cur >= 0 ? (cur / N) * N : 0;
  const bool tracking = cur >= 0 && held && !ls.restartPending && ls.position > 0;

  float gf = L.gate / 100.0f;
  if (L.gateMode == GateMode::Fixed) gf = L.gateMs / stepMs;
  if (L.gateMode == GateMode::Legato) gf = 1.0f;
  int bw = int(gf * stepMs * gw / windowMs + 0.5f) - (gf <= 1.0f ? 1 : 0);
  if (bw < 2) bw = 2;

  // RANDOM: replay the lane's seeded picks up to the first position shown.
  const bool random = L.mode == ArpMode::Random;
  long pFirst = tracking ? long(ls.position) - 1 - (cur - base) : 0;
  Rng rng(L.seed);
  long rngAt = 0;

  c.setClip(vx + pL, vy + pT - 4, gw, gh + 4);
  int activeX = -1;
  for (int k = 0; k < N; ++k) {
    const long pos = pFirst + k;
    if (pos < 0) continue;
    size_t idx;
    if (random) {
      uint32_t pick = 0;
      while (rngAt <= pos) {
        pick = rng.below(uint32_t(len));
        ++rngAt;
      }
      idx = pick;
    } else {
      idx = size_t(pos) % len;
    }
    const NoteVel nv = seq[idx];
    const int x = vx + pL + int(k * stepMs * gw / windowMs + 0.5f);
    const bool active = cur >= 0 && base + k == cur && held;
    if (active) activeX = x;
    const Color col = active ? pal::white : fade(pal::lane(lane_), uint8_t(64 + 191 * nv.vel / 127));
    c.fillRect(x, yOf(nv.note), bw, bh, col);
  }
  if (activeX >= 0) {
    const int colW = gw / N > 2 ? gw / N : 2;
    c.fillRect(activeX, vy + pT - 3, colW, 2, pal::white);
  }
  c.clearClip();

  if (free) {
    char t[24];
    snprintf(t, sizeof t, "FREE \xC2\xB7 %uMS", unsigned(L.rateMs));
    c.text(vx + pL + 3, vy + VH - pB - 2 - c.fontHeight(Font::Small), t, Font::Small, fade(pal::cyan, 180));
  }
}

void App::drawPlaceholder(Canvas& c) {
  const int cx = kWidth / 2, cy = kBodyY + kBodyH / 2;
  char name[8];
  if (tab_ == Tab::Arp)
    snprintf(name, sizeof name, "%s", lane_ == 0 ? "ARP1" : "ARP2");
  else
    snprintf(name, sizeof name, "%s", kTabNames[int(tab_)]);
  richText(c, cx, cy - 22, name, Font::Big, pal::cyan, Align::Center);
  richText(c, cx, cy + 2, "Not built yet", Font::Row, rgb(0xcf, 0xc9, 0xd6), Align::Center);
  richText(c, cx, cy + 18, "BACK \xE2\x97\x80 \xC2\xB7 PAGE \xE2\x96\xB6", Font::Small, pal::dim, Align::Center);
}

void App::drawHints(Canvas& c) {
  const bool sh = shift();
  char left[48], right[48];
  if (tab_ == Tab::Arp) {
    const ArpRow r = ArpRow(sel_);
    char sec[16];
    const char* secName = nullptr;
    const bool hasSec = rowSecondary(r, lanes_[lane_], sec, sizeof sec, &secName);
    if (!rowBuilt(r))
      snprintf(left, sizeof left, "\xE2\x96\xB2\xE2\x96\xBC ROW \xC2\xB7 NOT BUILT YET");
    else if (sh)
      snprintf(left, sizeof left, "%s", hasSec ? "" : "NO SHIFT OPTION");
    else
      snprintf(left, sizeof left, "\xE2\x96\xB2\xE2\x96\xBC ROW \xC2\xB7 \xE2\x97\x80\xE2\x96\xB6 / KNOB: VALUE");
    if (sh && hasSec && rowBuilt(r)) snprintf(left, sizeof left, "\xE2\x97\x80\xE2\x96\xB6 / KNOB: %s", secName);

    if (sh)
      snprintf(right, sizeof right, "MODE:LANE");
    else if (hasSec)
      snprintf(right, sizeof right, "SHIFT: %s", secName);
    else
      snprintf(right, sizeof right, "SHIFT+MODE: ARP %d", 2 - lane_);
  } else {
    snprintf(left, sizeof left, "PAGE \xE2\x96\xB6 \xC2\xB7 \xE2\x97\x80 BACK");
    snprintf(right, sizeof right, "%s", tab_ == Tab::Patch ? "PAGE \xE2\x96\xB6 ARP" : "");
  }
  richText(c, 10, kHintY, left, Font::Small, kHintText);
  richText(c, kWidth - 10, kHintY, right, Font::Small, sh ? pal::magenta : kHintText, Align::Right);
}

void App::drawToast(Canvas& c, uint64_t nowUs) {
  if (!toast_[0] || nowUs >= toastUntilUs_) return;
  const Font f = Font::Row;
  const int w = c.textWidth(toast_, f) + 16, h = c.fontHeight(f) + 6;
  const int x = (kWidth - w) / 2, y = 107 - h / 2;
  c.fillRect(x, y, w, h, rgb(0x0d, 0x0d, 0x10));
  c.drawRect(x, y, w, h, pal::cyan);
  c.text(x + 8, y + 3, toast_, f, pal::cyan);
}

}  // namespace carmi::ui
