#include "ui/serial_keys.h"

namespace carmi::ui {

namespace {

struct Emitter {
  InputEvent* out;
  size_t max;
  size_t n = 0;
  void push(const InputEvent& e) {
    if (n < max) out[n++] = e;
  }
  void tap(Key k) {
    push(InputEvent::down(k));
    push(InputEvent::up(k));
  }
};

}  // namespace

size_t SerialKeyDecoder::poll(uint64_t nowUs, InputEvent* out, size_t max) {
  Emitter em{out, max};
  if (esc_ == Esc::Got && nowUs - escUs_ >= kEscTimeoutUs) {
    esc_ = Esc::None;
    em.tap(Key::Back);
  }
  if (backHeld_ && nowUs >= backUpUs_) {
    backHeld_ = false;
    em.push(InputEvent::up(Key::Back));
  }
  return em.n;
}

size_t SerialKeyDecoder::feed(char ch, uint64_t nowUs, InputEvent* out, size_t max) {
  Emitter em{out, max};
  const auto c = static_cast<unsigned char>(ch);

  // Escape sequences: ESC [ A (normal) or ESC O A (application cursor mode).
  if (esc_ == Esc::Got) {
    if (c == '[' || c == 'O') {
      esc_ = Esc::Csi;
      return 0;
    }
    esc_ = Esc::None;
    em.tap(Key::Back);  // a lone Esc, then handle this character normally
  } else if (esc_ == Esc::Csi) {
    if (c >= 0x40 && c <= 0x7E) {  // final byte
      esc_ = Esc::None;
      switch (c) {
        case 'A': em.tap(Key::Up); break;
        case 'B': em.tap(Key::Down); break;
        case 'C': em.tap(Key::Right); break;
        case 'D': em.tap(Key::Left); break;
        default: break;  // other sequences (F-keys, Delete...) are ignored
      }
    }
    return em.n;  // parameter bytes: keep consuming
  }

  // Enter arrives as CR, LF or CR LF: one OK either way.
  const bool wasCr = lastWasCr_;
  lastWasCr_ = c == '\r';
  if (c == '\n' && wasCr) return em.n;

  switch (c) {
    case 0x1B:
      esc_ = Esc::Got;
      escUs_ = nowUs;
      break;
    case '\r':
    case '\n': em.tap(Key::Ok); break;
    case 0x7F:
    case 0x08: em.tap(Key::Back); break;
    case '\t': em.tap(Key::Page); break;
    case ' ': em.tap(Key::Play); break;
    case 'm': case 'M': em.tap(Key::Mode); break;
    case 'h': case 'H': em.tap(Key::Hold); break;
    case 'n': case 'N': em.tap(Key::Menu); break;
    case 's': case 'S': em.tap(Key::Shift); break;
    case '[': em.push(InputEvent::turn(-1)); break;
    case ']': em.push(InputEvent::turn(1)); break;
    case '/':
      em.push(InputEvent::encoderDown());
      em.push(InputEvent::encoderUp());
      break;
    case '!':
      if (!backHeld_) {
        backHeld_ = true;
        backUpUs_ = nowUs + kLongPressUs;
        em.push(InputEvent::down(Key::Back));
      }
      break;
    default: break;
  }
  return em.n;
}

}  // namespace carmi::ui
