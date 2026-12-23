#include "engine/params.h"

#include <cstddef>

namespace carmi {

namespace {

template <typename E, size_t N>
const char* pick(const char* const (&labels)[N], E v) {
  static_assert(N == size_t(E::Count), "label table size");
  const size_t i = size_t(v);
  return i < N ? labels[i] : "?";
}

template <typename T>
T clampTo(T v, T lo, T hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

template <typename E>
E clampEnum(E v) {
  return size_t(v) < size_t(E::Count) ? v : E(0);
}

}  // namespace

const char* label(ArpMode v) {
  static const char* const t[] = {"UP",       "DOWN",     "UP DOWN", "CONVERGE", "DIVERGE",
                                  "PINKY UP", "THUMB UP", "PLAYED",  "RANDOM"};
  return pick(t, v);
}
const char* label(Rate v) {
  static const char* const t[] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
  return pick(t, v);
}
const char* label(RateSync v) {
  static const char* const t[] = {"SYNC", "FREE"};
  return pick(t, v);
}
const char* label(RangeDir v) {
  static const char* const t[] = {"UP", "DOWN", "BOTH"};
  return pick(t, v);
}
const char* label(GateMode v) {
  static const char* const t[] = {"%", "FIXED", "LEGATO"};
  return pick(t, v);
}
const char* label(DistMode v) {
  static const char* const t[] = {"CHROM", "SCALE"};
  return pick(t, v);
}
const char* label(NoteSource v) {
  static const char* const t[] = {"CHORDS", "INPUT", "OFF"};
  return pick(t, v);
}

uint8_t stepsPerBar(Rate r) {
  static const uint8_t t[] = {4, 8, 12, 16, 24, 32};
  static_assert(sizeof(t) == size_t(Rate::Count), "rate table size");
  const size_t i = size_t(r);
  return i < sizeof(t) ? t[i] : 16;
}

void LaneParams::clamp() {
  using namespace limits;
  mode = clampEnum(mode);
  rate = clampEnum(rate);
  rateSync = clampEnum(rateSync);
  rangeDir = clampEnum(rangeDir);
  gateMode = clampEnum(gateMode);
  distMode = clampEnum(distMode);
  source = clampEnum(source);
  rateMs = clampTo(rateMs, kRateMsMin, kRateMsMax);
  range = clampTo(range, kRangeMin, kRangeMax);
  gate = clampTo(gate, kGateMin, kGateMax);
  gateMs = clampTo(gateMs, kGateMsMin, kGateMsMax);
  distance = clampTo(distance, kDistanceMin, kDistanceMax);
  octave = clampTo(octave, kOctaveMin, kOctaveMax);
  channel &= 0x0F;
}

}  // namespace carmi
