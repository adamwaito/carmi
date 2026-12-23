#pragma once
// Desktop keyboard and mouse -> CARMI keys and encoder, for the simulator.
//
// Two layouts work at once:
//  - the mockup's shortcuts (arrows, Return, Backspace, Tab, Space, M, H, N,
//    Shift, [ ] and / for the encoder), and
//  - a macropad programmed to send F13-F24 for the 12 keys in grid order
//    (Mode, Hold, Play, Shift / Back, Up, OK, Page / Left, Down, Right, Menu),
//    with the encoder sending [ and ] and its push sending /.
// The mouse wheel also turns the encoder.

#include "engine/ring_buffer.h"
#include "ui/input.h"

namespace carmi::sim {

class SimKeys {
 public:
  // Starts listening to SDL events (call after SDL_Init).
  void install();
  bool pop(ui::InputEvent& e) { return q_.pop(e); }

  // Used by the SDL event watch.
  void push(const ui::InputEvent& e) { q_.push(e); }

 private:
  RingBuffer<ui::InputEvent, 256> q_;
};

}  // namespace carmi::sim
