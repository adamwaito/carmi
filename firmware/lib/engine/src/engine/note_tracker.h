#pragma once
// Counts holders per (channel, note) across lanes and Thru, so overlapping
// sources never cut each other short:
//  - a note that's already sounding is retriggered with note-off then note-on;
//  - the final note-off goes out only when the last holder lets go.

#include <cstdint>

#include "engine/midi.h"

namespace carmi {

class NoteTracker {
 public:
  explicit NoteTracker(MidiSink& out) : out_(out) {}

  void noteOn(uint8_t ch, uint8_t note, uint8_t vel);
  void noteOff(uint8_t ch, uint8_t note);

  // Send a note-off for everything sounding and forget all holders.
  void allOff();

  uint8_t holders(uint8_t ch, uint8_t note) const { return counts_[ch & 0x0F][note & 0x7F]; }

 private:
  MidiSink& out_;
  uint8_t counts_[16][128] = {};
};

}  // namespace carmi
