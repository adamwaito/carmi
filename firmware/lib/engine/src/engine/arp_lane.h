#pragma once
// One arp lane: its held notes, step position, and the notes it has sounding.

#include <cstddef>
#include <cstdint>

#include "engine/arp_modes.h"
#include "engine/note_tracker.h"
#include "engine/params.h"
#include "engine/rng.h"
#include "engine/scales.h"
#include "engine/tempo_clock.h"

namespace carmi {

class ArpLane {
 public:
  LaneParams params;

  // Notes routed to this lane (played order is kept for PLAYED).
  void noteOn(uint8_t note, uint8_t vel);
  void noteOff(uint8_t note, NoteTracker& out);
  void clearHeld(NoteTracker& out);
  size_t heldCount() const { return heldCount_; }

  void transportStart();
  void transportStop(NoteTracker& out);

  // Synced lanes: called for every clock tick; fires a step on step boundaries.
  void onTick(uint32_t tick, uint64_t tickUs, const TempoClock& clock, KeyScale ks, NoteTracker& out);
  // Every engine update: ends notes whose gate is over and runs FREE-rate steps.
  void update(uint64_t nowUs, bool running, KeyScale ks, NoteTracker& out);

  // End every note this lane has sounding.
  void releaseAll(NoteTracker& out);

  uint32_t position() const { return pos_; }
  bool restartPending() const { return restart_; }
  const NoteVel* held() const { return held_; }
  int16_t lastNote() const { return lastNote_; }
  size_t soundingCount() const { return pendingCount_; }

 private:
  struct Pending {
    uint64_t offUs;
    uint8_t ch;
    uint8_t note;
    bool legato;  // ends when the next step starts, or when keys are released
  };
  static constexpr size_t kMaxPending = 16;

  void fireStep(uint64_t atUs, uint64_t stepUs, KeyScale ks, NoteTracker& out);
  void releaseDue(uint64_t nowUs, NoteTracker& out);
  void releaseLegato(NoteTracker& out);
  void removePending(size_t i);
  bool active() const { return params.source != NoteSource::Off && heldCount_ > 0; }

  NoteVel held_[kMaxHeld] = {};
  size_t heldCount_ = 0;
  Pending pending_[kMaxPending] = {};
  size_t pendingCount_ = 0;
  uint32_t pos_ = 0;
  bool restart_ = true;      // start the pattern from the top on the next step
  bool freeArmed_ = false;   // FREE rate: next step time is valid
  uint64_t nextFreeUs_ = 0;
  int16_t lastNote_ = -1;
  Rng rng_;
};

}  // namespace carmi
