#pragma once
// Per-lane arp parameters, their ranges and on-screen labels.

#include <cstdint>

namespace carmi {

enum class ArpMode : uint8_t { Up, Down, UpDown, Converge, Diverge, PinkyUp, ThumbUp, Played, Random, Count };
enum class Rate : uint8_t { Quarter, Eighth, EighthTriplet, Sixteenth, SixteenthTriplet, ThirtySecond, Count };
enum class RateSync : uint8_t { Sync, Free, Count };
enum class RangeDir : uint8_t { Up, Down, Both, Count };
enum class GateMode : uint8_t { Percent, Fixed, Legato, Count };
enum class DistMode : uint8_t { Chromatic, Scale, Count };
// CHORDS is the spec default; it is wired up with the chord engine (build step 3).
// Until then a CHORDS lane is silent.
enum class NoteSource : uint8_t { Chords, Input, Off, Count };

const char* label(ArpMode v);
const char* label(Rate v);
const char* label(RateSync v);
const char* label(RangeDir v);
const char* label(GateMode v);
const char* label(DistMode v);
const char* label(NoteSource v);

// Internal clock resolution.
constexpr uint32_t kPpqn = 96;
constexpr uint32_t kTicksPerBar = 4 * kPpqn;

uint8_t stepsPerBar(Rate r);
inline uint32_t ticksPerStep(Rate r) { return kTicksPerBar / stepsPerBar(r); }

namespace limits {
constexpr uint8_t kRangeMin = 1, kRangeMax = 4;
constexpr uint8_t kGateMin = 10, kGateMax = 200;          // %
constexpr uint16_t kGateMsMin = 5, kGateMsMax = 2000;     // FIXED gate
constexpr uint16_t kRateMsMin = 20, kRateMsMax = 2000;    // FREE rate
constexpr int8_t kDistanceMin = -12, kDistanceMax = 24;   // semitones or degrees
constexpr int8_t kOctaveMin = -3, kOctaveMax = 3;
constexpr uint16_t kTempoMin = 200, kTempoMax = 3000;     // tenths of BPM
}  // namespace limits

struct LaneParams {
  ArpMode mode = ArpMode::Up;
  Rate rate = Rate::Sixteenth;
  RateSync rateSync = RateSync::Sync;
  uint16_t rateMs = 180;
  uint8_t range = 1;
  RangeDir rangeDir = RangeDir::Up;
  uint8_t gate = 50;
  GateMode gateMode = GateMode::Percent;
  uint16_t gateMs = 120;
  int8_t distance = 12;
  DistMode distMode = DistMode::Chromatic;
  int8_t octave = 0;
  uint32_t seed = 0;
  uint8_t channel = 0;  // 0-15
  NoteSource source = NoteSource::Input;

  // Pull every value back into its legal range.
  void clamp();
};

}  // namespace carmi
