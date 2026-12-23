#include "ui/hid_keys.h"

namespace carmi::ui {

namespace {

enum class Act : uint8_t { None, Key, TurnUp, TurnDown, Push };

struct Action {
  Act act = Act::None;
  Key key = Key::Ok;
};

// HID keyboard usage codes (USB HID Usage Tables, page 0x07).
Action actionFor(uint8_t u) {
  if (u >= 0x68 && u <= 0x73) return {Act::Key, Key(u - 0x68)};  // F13-F24, grid order
  switch (u) {
    case 0x52: return {Act::Key, Key::Up};
    case 0x51: return {Act::Key, Key::Down};
    case 0x50: return {Act::Key, Key::Left};
    case 0x4F: return {Act::Key, Key::Right};
    case 0x28:  // Return
    case 0x58:  // keypad Enter
      return {Act::Key, Key::Ok};
    case 0x2A:  // Backspace
    case 0x29:  // Esc
      return {Act::Key, Key::Back};
    case 0x2B: return {Act::Key, Key::Page};  // Tab
    case 0x2C: return {Act::Key, Key::Play};  // Space
    case 0x10: return {Act::Key, Key::Mode};  // M
    case 0x0B: return {Act::Key, Key::Hold};  // H
    case 0x11: return {Act::Key, Key::Menu};  // N
    case 0x2F: return {Act::TurnDown, Key::Ok};  // [
    case 0x30: return {Act::TurnUp, Key::Ok};    // ]
    case 0x38: return {Act::Push, Key::Ok};      // /
    default: return {};
  }
}

bool contains(const uint8_t* keys, size_t n, uint8_t u) {
  for (size_t i = 0; i < n; ++i)
    if (keys[i] == u) return true;
  return false;
}

constexpr uint8_t kShiftMods = 0x02 | 0x20;  // left and right Shift

}  // namespace

void HidKeyboardDecoder::reset() {
  prevMods_ = 0;
  for (uint8_t& k : prev_) k = 0;
}

size_t HidKeyboardDecoder::feed(const uint8_t* r, size_t len, InputEvent* out, size_t max) {
  if (len < 3) return 0;
  size_t n = 0;
  auto emit = [&](const InputEvent& e) {
    if (n < max) out[n++] = e;
  };

  const uint8_t mods = r[0];
  uint8_t cur[6] = {};
  const size_t count = len - 2 < 6 ? len - 2 : 6;
  for (size_t i = 0; i < count; ++i) cur[i] = r[2 + i];

  // ErrorRollOver (too many keys): keep the previous state.
  if (cur[0] == 0x01) return 0;

  // Shift (a modifier, not a key code).
  const bool shiftWas = prevMods_ & kShiftMods, shiftNow = mods & kShiftMods;
  if (shiftNow && !shiftWas) emit(InputEvent::down(Key::Shift));

  // Releases first, then presses, so a quick re-press reads as up-then-down.
  for (uint8_t u : prev_) {
    if (!u || contains(cur, 6, u)) continue;
    const Action a = actionFor(u);
    if (a.act == Act::Key) emit(InputEvent::up(a.key));
    if (a.act == Act::Push) emit(InputEvent::encoderUp());
  }
  for (uint8_t u : cur) {
    if (!u || contains(prev_, 6, u)) continue;
    const Action a = actionFor(u);
    switch (a.act) {
      case Act::Key: emit(InputEvent::down(a.key)); break;
      case Act::TurnUp: emit(InputEvent::turn(1)); break;
      case Act::TurnDown: emit(InputEvent::turn(-1)); break;
      case Act::Push: emit(InputEvent::encoderDown()); break;
      default: break;
    }
  }

  if (!shiftNow && shiftWas) emit(InputEvent::up(Key::Shift));

  prevMods_ = mods;
  for (size_t i = 0; i < 6; ++i) prev_[i] = cur[i];
  return n;
}

}  // namespace carmi::ui
