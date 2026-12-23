#pragma once
// Characters typed in a serial terminal -> CARMI key and encoder events.
//
// A stopgap for driving the device UI over USB serial (`pio device monitor`)
// before the macropad's USB host port is wired, and handy for testing later.
// A terminal sends characters, not key-down/up, so each key is a tap: down and
// up together. Same shortcuts as the simulator where a terminal can send them:
//
//   arrows        Up/Down/Left/Right      Return       OK
//   Backspace/Esc Back                    Tab          Page
//   Space         Play                    m / h / n    Mode / Hold / Menu
//   s             Shift (a tap latches it for the next key, as in the mockup)
//   [ / ]         encoder turn            /            encoder push
//   !             long-press Back (panic)
//
// Letters are case-insensitive. Unknown characters are ignored.

#include <cstddef>
#include <cstdint>

#include "ui/input.h"

namespace carmi::ui {

class SerialKeyDecoder {
 public:
  static constexpr uint64_t kEscTimeoutUs = 50000;   // lone Esc vs. an arrow's escape sequence
  static constexpr uint64_t kLongPressUs = 900000;   // '!' holds Back this long (panic is 700 ms)

  // Feed one received character. Writes up to `max` events; returns how many.
  size_t feed(char c, uint64_t nowUs, InputEvent* out, size_t max);

  // Call regularly: finishes a lone Esc and releases a long-pressed Back.
  size_t poll(uint64_t nowUs, InputEvent* out, size_t max);

 private:
  enum class Esc : uint8_t { None, Got, Csi };
  Esc esc_ = Esc::None;
  uint64_t escUs_ = 0;
  bool lastWasCr_ = false;
  bool backHeld_ = false;
  uint64_t backUpUs_ = 0;
};

}  // namespace carmi::ui
