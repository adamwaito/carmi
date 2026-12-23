#include "engine/tempo_clock.h"

namespace carmi {

void TempoClock::setTempo(uint16_t bpm10) {
  if (bpm10 < limits::kTempoMin) bpm10 = limits::kTempoMin;
  if (bpm10 > limits::kTempoMax) bpm10 = limits::kTempoMax;
  if (running_ && next_ > 0) {
    // Re-anchor on the last tick so the next one comes one new period later.
    anchorUs_ = tickTime(next_ - 1);
    anchorTick_ = next_ - 1;
  }
  bpm10_ = bpm10;
}

void TempoClock::start(uint64_t nowUs) {
  anchorUs_ = nowUs;
  anchorTick_ = 0;
  next_ = 0;
  running_ = true;
}

bool TempoClock::poll(uint64_t nowUs, uint32_t& tick, uint64_t& tickUs) {
  if (!running_) return false;
  const uint64_t t = tickTime(next_);
  if (t > nowUs) return false;
  tick = next_++;
  tickUs = t;
  return true;
}

}  // namespace carmi
