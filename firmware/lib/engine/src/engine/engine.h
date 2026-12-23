#pragma once
// The hardware-free core. Feed it MIDI in and the current time; drain MIDI out.
//
//   engine.midiIn(msg, now);     // from any MIDI input
//   engine.update(now);          // as often as possible (every loop pass)
//   while (engine.popOutput(m))  // to the MIDI outputs
//
// Time is a monotonic microsecond count (uint64_t, never wraps in practice).

#include <cstddef>
#include <cstdint>

#include "engine/arp_lane.h"
#include "engine/control.h"
#include "engine/midi.h"
#include "engine/note_tracker.h"
#include "engine/params.h"
#include "engine/ring_buffer.h"
#include "engine/scales.h"
#include "engine/tempo_clock.h"

namespace carmi {

class Engine : private MidiSink {
 public:
  static constexpr size_t kLaneCount = 2;
  static constexpr int8_t kOmni = -1;

  Engine();

  void midiIn(const MidiMsg& m, uint64_t nowUs);
  void update(uint64_t nowUs);

  void start(uint64_t nowUs);
  void stop();
  bool playing() const { return clock_.running(); }

  void setTempo(uint16_t bpm10) { clock_.setTempo(bpm10); }
  uint16_t tempo() const { return clock_.tempo(); }

  // Edit freely between updates; values are clamped when used.
  LaneParams& lane(size_t i) { return lanes_[i < kLaneCount ? i : 0].params; }
  const ArpLane& laneState(size_t i) const { return lanes_[i < kLaneCount ? i : 0]; }

  KeyScale keyScale;
  int8_t inputChannel = kOmni;  // 0-15, or kOmni

  // All notes off on every channel, clear held notes.
  void panic();

  bool popOutput(MidiMsg& m) { return out_.pop(m); }

  // UI link.
  void apply(const EngineCommand& c, uint64_t nowUs);
  void snapshot(EngineSnapshot& s) const;

 private:
  void send(const MidiMsg& m) override { out_.push(m); }

  RingBuffer<MidiMsg, 512> out_;
  NoteTracker tracker_{*this};
  TempoClock clock_;
  ArpLane lanes_[kLaneCount];
};

}  // namespace carmi
