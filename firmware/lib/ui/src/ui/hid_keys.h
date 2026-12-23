#pragma once
// USB HID boot-keyboard reports -> CARMI key and encoder events.
//
// Same layout as the simulator (docs/simulator.md), so one macropad
// programming works for both:
//  - F13-F24: the 12 keys in grid order (Mode, Hold, Play, Shift / Back, Up,
//    OK, Page / Left, Down, Right, Menu)
//  - [ and ]: encoder turn; /: encoder push
//  - the mockup's shortcuts too (arrows, Return, Backspace, Esc, Tab, Space,
//    M, H, N, either Shift), so a plain USB keyboard also works.

#include <cstddef>
#include <cstdint>

#include "ui/input.h"

namespace carmi::ui {

class HidKeyboardDecoder {
 public:
  // `report` is a boot-protocol keyboard report: modifiers, reserved, then up
  // to six key usage codes. Writes up to `max` events; returns how many.
  size_t feed(const uint8_t* report, size_t len, InputEvent* out, size_t max);

  void reset();

 private:
  uint8_t prevMods_ = 0;
  uint8_t prev_[6] = {};
};

}  // namespace carmi::ui
