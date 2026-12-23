#pragma once
// The narrow interface between the UI and the engine. Both travel through
// SPSC queues, so the UI never touches engine state directly:
//   UI -> engine: EngineCommand (parameter edits, transport)
//   engine -> UI: EngineSnapshot (what's playing, for drawing)

#include <cstddef>
#include <cstdint>

#include "engine/arp_modes.h"
#include "engine/params.h"
#include "engine/scales.h"

namespace carmi {

struct EngineCommand {
  enum class Type : uint8_t { SetLane, SetTempo, SetKeyScale, SetInputChannel, Start, Stop, Panic };

  Type type = Type::Stop;
  uint8_t lane = 0;
  LaneParams params;      // SetLane
  uint16_t tempo = 1200;  // SetTempo, tenths of BPM
  KeyScale keyScale;      // SetKeyScale
  int8_t inputChannel = -1;  // SetInputChannel, -1 = omni

  static EngineCommand setLane(uint8_t lane, const LaneParams& p) {
    EngineCommand c;
    c.type = Type::SetLane;
    c.lane = lane;
    c.params = p;
    return c;
  }
  static EngineCommand setTempo(uint16_t bpm10) {
    EngineCommand c;
    c.type = Type::SetTempo;
    c.tempo = bpm10;
    return c;
  }
  static EngineCommand setKeyScale(KeyScale ks) {
    EngineCommand c;
    c.type = Type::SetKeyScale;
    c.keyScale = ks;
    return c;
  }
  static EngineCommand simple(Type t) {
    EngineCommand c;
    c.type = t;
    return c;
  }
};

struct LaneSnapshot {
  NoteVel held[kMaxHeld];  // played order
  uint8_t heldCount = 0;
  uint32_t position = 0;   // steps fired since the pattern last restarted
  bool restartPending = true;  // the next step starts the pattern from the top
  int16_t lastNote = -1;   // last note this lane started, or -1
  uint8_t sounding = 0;    // notes this lane has sounding now
};

struct EngineSnapshot {
  bool playing = false;
  uint16_t tempo = 1200;
  uint32_t tick = 0;  // current clock tick (kPpqn per quarter) while playing
  LaneSnapshot lanes[2];
};

}  // namespace carmi
