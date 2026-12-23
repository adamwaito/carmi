#pragma once
// Arp modes as "expand the held notes into a pool, then order the pool".
// Pure functions over fixed-size arrays; no state, no heap.

#include <cstddef>
#include <cstdint>

#include "engine/params.h"
#include "engine/scales.h"

namespace carmi {

struct NoteVel {
  uint8_t note;
  uint8_t vel;
};

constexpr size_t kMaxHeld = 16;
constexpr size_t kMaxPool = kMaxHeld * limits::kRangeMax;
constexpr size_t kMaxSequence = kMaxPool * 2;  // PINKY UP / THUMB UP double the pool

// Expand `held` (in played order) across Range, Direction and Distance, after
// shifting by Octave. Repeats are octave-offset outer, held notes inner, so
// PLAYED keeps the played order within each repeat. Notes that land outside
// 0-127 are dropped. Returns the pool size (<= kMaxPool).
//
// With Distance in SCALE mode each repeat moves by `distance` scale degrees and
// lands in key; the held notes themselves (offset 0) are never altered.
size_t buildPool(const NoteVel* held, size_t count, const LaneParams& p, KeyScale ks, NoteVel* out);

// One cycle of the lane's mode over the pool. RANDOM returns the sorted pool;
// the lane picks from it at random each step. Returns the length (<= kMaxSequence).
size_t buildSequence(const NoteVel* held, size_t count, const LaneParams& p, KeyScale ks, NoteVel* out);

}  // namespace carmi
