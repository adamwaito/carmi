#pragma once
// Internal clock at kPpqn ticks per quarter note. Tick times are computed from
// an anchor with integer maths, so there's no drift, and tempo changes take
// effect from the last tick without a jump.
//
// External MIDI clock (24 PPQN in, interpolated to kPpqn) will feed the same
// tick stream.

#include <cstdint>

#include "engine/params.h"

namespace carmi {

class TempoClock {
 public:
  // Tempo in tenths of BPM (1200 = 120.0 BPM).
  void setTempo(uint16_t bpm10);
  uint16_t tempo() const { return bpm10_; }

  // Tick 0 is due at nowUs.
  void start(uint64_t nowUs);
  void stop() { running_ = false; }
  bool running() const { return running_; }
  // The last tick consumed by poll() (0 before the first).
  uint32_t currentTick() const { return next_ ? next_ - 1 : 0; }

  // If the next tick is due at or before nowUs, consume it and return true.
  bool poll(uint64_t nowUs, uint32_t& tick, uint64_t& tickUs);

  // Length of `ticks` at the current tempo, in microseconds (rounded down).
  uint64_t ticksToUs(uint32_t ticks) const {
    return uint64_t(ticks) * 600000000ULL / (uint64_t(bpm10_) * kPpqn);
  }

 private:
  uint64_t tickTime(uint32_t tick) const { return anchorUs_ + ticksToUs(tick - anchorTick_); }

  uint16_t bpm10_ = 1200;
  bool running_ = false;
  uint64_t anchorUs_ = 0;
  uint32_t anchorTick_ = 0;
  uint32_t next_ = 0;
};

}  // namespace carmi
