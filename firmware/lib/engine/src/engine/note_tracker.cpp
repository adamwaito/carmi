#include "engine/note_tracker.h"

namespace carmi {

void NoteTracker::noteOn(uint8_t ch, uint8_t note, uint8_t vel) {
  ch &= 0x0F;
  note &= 0x7F;
  if (vel == 0) vel = 1;  // velocity 0 would read as note-off
  uint8_t& c = counts_[ch][note];
  if (c > 0) out_.send(MidiMsg::noteOff(ch, note));
  out_.send(MidiMsg::noteOn(ch, note, vel));
  if (c < 255) ++c;
}

void NoteTracker::noteOff(uint8_t ch, uint8_t note) {
  ch &= 0x0F;
  note &= 0x7F;
  uint8_t& c = counts_[ch][note];
  if (c == 0) return;
  if (--c == 0) out_.send(MidiMsg::noteOff(ch, note));
}

void NoteTracker::allOff() {
  for (uint8_t ch = 0; ch < 16; ++ch) {
    for (uint8_t n = 0; n < 128; ++n) {
      if (counts_[ch][n]) {
        out_.send(MidiMsg::noteOff(ch, n));
        counts_[ch][n] = 0;
      }
    }
  }
}

}  // namespace carmi
