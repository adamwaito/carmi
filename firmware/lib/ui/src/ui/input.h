#pragma once
// Key and encoder events, already decoded from the hardware (or the simulator).

#include <cstdint>

namespace carmi::ui {

// The 4x3 grid in reading order.
enum class Key : uint8_t { Mode, Hold, Play, Shift, Back, Up, Ok, Page, Left, Down, Right, Menu, Count };

const char* keyName(Key k);  // "MODE", "HOLD", ... (for scripts and logs)
bool parseKey(const char* s, Key& k);

struct InputEvent {
  enum class Type : uint8_t { KeyDown, KeyUp, Turn, EncoderDown, EncoderUp };

  Type type = Type::KeyDown;
  Key key = Key::Ok;
  int8_t delta = 0;     // Turn: detents, + is clockwise
  bool repeat = false;  // KeyDown from auto-repeat

  static InputEvent down(Key k, bool repeat = false) { return InputEvent{Type::KeyDown, k, 0, repeat}; }
  static InputEvent up(Key k) { return InputEvent{Type::KeyUp, k, 0, false}; }
  static InputEvent turn(int d) { return InputEvent{Type::Turn, Key::Ok, int8_t(d), false}; }
  static InputEvent encoderDown() { return InputEvent{Type::EncoderDown, Key::Ok, 0, false}; }
  static InputEvent encoderUp() { return InputEvent{Type::EncoderUp, Key::Ok, 0, false}; }
};

}  // namespace carmi::ui
