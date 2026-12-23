#pragma once
// MIDI message type shared by the engine and the HAL. No Arduino headers.

#include <cstdint>

namespace carmi {

namespace midi {
constexpr uint8_t kNoteOff = 0x80;
constexpr uint8_t kNoteOn = 0x90;
constexpr uint8_t kPolyPressure = 0xA0;
constexpr uint8_t kControlChange = 0xB0;
constexpr uint8_t kProgramChange = 0xC0;
constexpr uint8_t kChannelPressure = 0xD0;
constexpr uint8_t kPitchBend = 0xE0;

constexpr uint8_t kCcAllNotesOff = 123;
}  // namespace midi

// A channel voice message. Channels are 0-15 here; the HAL converts to 1-16.
struct MidiMsg {
  uint8_t status = 0;
  uint8_t data1 = 0;
  uint8_t data2 = 0;

  constexpr uint8_t type() const { return status & 0xF0; }
  constexpr uint8_t channel() const { return status & 0x0F; }

  static constexpr MidiMsg make(uint8_t type, uint8_t ch, uint8_t d1, uint8_t d2 = 0) {
    return MidiMsg{uint8_t(type | (ch & 0x0F)), uint8_t(d1 & 0x7F), uint8_t(d2 & 0x7F)};
  }
  static constexpr MidiMsg noteOn(uint8_t ch, uint8_t note, uint8_t vel) {
    return make(midi::kNoteOn, ch, note, vel);
  }
  static constexpr MidiMsg noteOff(uint8_t ch, uint8_t note) {
    return make(midi::kNoteOff, ch, note, 0);
  }
};

constexpr bool operator==(const MidiMsg& a, const MidiMsg& b) {
  return a.status == b.status && a.data1 == b.data1 && a.data2 == b.data2;
}

// Where the engine sends its output.
class MidiSink {
 public:
  virtual void send(const MidiMsg& m) = 0;

 protected:
  ~MidiSink() = default;
};

}  // namespace carmi
