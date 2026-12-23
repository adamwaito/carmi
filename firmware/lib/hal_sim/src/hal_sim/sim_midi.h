#pragma once
// Mac MIDI for the simulator (CoreMIDI through RtMidi).
//
// Always creates virtual ports "CARMI In" and "CARMI Out" that a DAW or soft
// synth can connect to, and optionally opens real ports whose names contain the
// given text (e.g. a keyboard and a USB MIDI interface).

#include <RtMidi.h>

#include <memory>
#include <string>
#include <vector>

#include "engine/midi.h"
#include "engine/ring_buffer.h"

namespace carmi::sim {

class SimMidi {
 public:
  SimMidi();
  ~SimMidi();

  static void listPorts();

  // `inMatch` / `outMatch`: case-insensitive part of a port name, or empty.
  // Returns false (with a message on stderr) if a named port wasn't found.
  bool open(const std::string& inMatch, const std::string& outMatch);

  // Engine thread.
  bool read(MidiMsg& m) { return in_.pop(m); }
  void send(const MidiMsg& m);

  // RtMidi callback thread.
  void received(const unsigned char* bytes, size_t n);

 private:
  std::vector<std::unique_ptr<RtMidiIn>> ins_;
  std::vector<std::unique_ptr<RtMidiOut>> outs_;
  RingBuffer<MidiMsg, 1024> in_;
};

}  // namespace carmi::sim
