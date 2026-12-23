#include "ui/arp_rows.h"

#include <cstdio>

namespace carmi::ui {

namespace {

template <typename E>
bool stepEnum(E& v, int dir) {
  int i = int(v) + dir;
  if (i < 0) i = 0;
  if (i > int(E::Count) - 1) i = int(E::Count) - 1;
  if (i == int(v)) return false;
  v = E(i);
  return true;
}

template <typename T>
bool stepNum(T& v, int delta, int lo, int hi) {
  int x = int(v) + delta;
  if (x < lo) x = lo;
  if (x > hi) x = hi;
  if (x == int(v)) return false;
  v = T(x);
  return true;
}

// FREE rate and FIXED gate ranges as the mockup sets them.
constexpr int kFreeRateMin = 20, kFreeRateMax = 1000, kFreeRateStep = 10;
constexpr int kFixedGateMin = 10, kFixedGateMax = 2000, kFixedGateStep = 10;
constexpr int kSeedMax = 99;

}  // namespace

const char* rowLabel(ArpRow r) {
  static const char* const t[] = {"Mode",   "Rate",      "Range", "Gate",        "Distance", "Octave",
                                  "Velocity", "Retrigger", "Swing", "Note Source", "ARP Lanes"};
  static_assert(sizeof(t) / sizeof(t[0]) == size_t(ArpRow::Count), "row labels");
  return size_t(r) < size_t(ArpRow::Count) ? t[size_t(r)] : "?";
}

bool rowBuilt(ArpRow r) {
  switch (r) {
    case ArpRow::Velocity:
    case ArpRow::Retrigger:
    case ArpRow::Swing:
    case ArpRow::Lanes:
      return false;
    default:
      return true;
  }
}

void rowValue(ArpRow r, const LaneParams& p, char* buf, size_t n) {
  switch (r) {
    case ArpRow::Mode:
      snprintf(buf, n, "%s", label(p.mode));
      break;
    case ArpRow::Rate:
      if (p.rateSync == RateSync::Free)
        snprintf(buf, n, "%uMS", unsigned(p.rateMs));
      else
        snprintf(buf, n, "%s", label(p.rate));
      break;
    case ArpRow::Range:
      snprintf(buf, n, "%u", unsigned(p.range));
      break;
    case ArpRow::Gate:
      if (p.gateMode == GateMode::Fixed)
        snprintf(buf, n, "%uMS", unsigned(p.gateMs));
      else if (p.gateMode == GateMode::Legato)
        snprintf(buf, n, "LEGATO");
      else
        snprintf(buf, n, "%u%%", unsigned(p.gate));
      break;
    case ArpRow::Distance:
      snprintf(buf, n, "%+d", int(p.distance));
      if (p.distance == 0) snprintf(buf, n, "0");
      break;
    case ArpRow::Octave:
      snprintf(buf, n, "%+d", int(p.octave));
      if (p.octave == 0) snprintf(buf, n, "0");
      break;
    // Not built yet: what the engine actually does today.
    case ArpRow::Velocity:
      snprintf(buf, n, "AS PLAYED");
      break;
    case ArpRow::Retrigger:
      snprintf(buf, n, "OFF");
      break;
    case ArpRow::Swing:
      snprintf(buf, n, "STRAIGHT");
      break;
    case ArpRow::Source:
      snprintf(buf, n, "%s", label(p.source));
      break;
    case ArpRow::Lanes:
      snprintf(buf, n, "UNLINKED");
      break;
    default:
      snprintf(buf, n, "?");
      break;
  }
}

bool rowSecondary(ArpRow r, const LaneParams& p, char* buf, size_t n, const char** hint) {
  const char* h = nullptr;
  switch (r) {
    case ArpRow::Mode:
      if (p.mode != ArpMode::Random) return false;
      snprintf(buf, n, "S%02u", unsigned(p.seed % 100));
      h = "SEED";
      break;
    case ArpRow::Rate:
      snprintf(buf, n, "%s", label(p.rateSync));
      h = "SYNC/FREE";
      break;
    case ArpRow::Range:
      snprintf(buf, n, "%s", label(p.rangeDir));
      h = "DIRECTION";
      break;
    case ArpRow::Gate:
      snprintf(buf, n, "%s", label(p.gateMode));
      h = "GATE MODE";
      break;
    case ArpRow::Distance:
      snprintf(buf, n, "%s", label(p.distMode));
      h = "CHROM/SCALE";
      break;
    case ArpRow::Retrigger:
      snprintf(buf, n, "BOTH");
      h = "SCOPE";
      break;
    case ArpRow::Swing:
      snprintf(buf, n, "16TH");
      h = "GRID";
      break;
    default:
      return false;  // Octave, Note Source, ARP Lanes; Velocity has none in AS PLAYED
  }
  if (hint) *hint = h;
  return true;
}

bool editPrimary(ArpRow r, LaneParams& p, int dir, bool coarse) {
  switch (r) {
    case ArpRow::Mode:
      return stepEnum(p.mode, dir);
    case ArpRow::Rate:
      if (p.rateSync == RateSync::Free)
        return stepNum(p.rateMs, dir * kFreeRateStep * (coarse ? 10 : 1), kFreeRateMin, kFreeRateMax);
      return stepEnum(p.rate, dir);
    case ArpRow::Range:
      return stepNum(p.range, dir, limits::kRangeMin, limits::kRangeMax);
    case ArpRow::Gate:
      if (p.gateMode == GateMode::Legato) return false;
      if (p.gateMode == GateMode::Fixed)
        return stepNum(p.gateMs, dir * kFixedGateStep * (coarse ? 10 : 1), kFixedGateMin, kFixedGateMax);
      return stepNum(p.gate, dir * 5 * (coarse ? 5 : 1), limits::kGateMin, limits::kGateMax);
    case ArpRow::Distance:
      return stepNum(p.distance, dir * (coarse ? 12 : 1), limits::kDistanceMin, limits::kDistanceMax);
    case ArpRow::Octave:
      return stepNum(p.octave, dir, limits::kOctaveMin, limits::kOctaveMax);
    case ArpRow::Source:
      return stepEnum(p.source, dir);
    default:
      return false;
  }
}

bool editSecondary(ArpRow r, LaneParams& p, int dir) {
  switch (r) {
    case ArpRow::Mode:
      if (p.mode != ArpMode::Random) return false;
      return stepNum(p.seed, dir, 0, kSeedMax);
    case ArpRow::Rate: {
      const bool changed = stepEnum(p.rateSync, dir);
      if (changed && p.rateSync == RateSync::Free) {
        if (p.rateMs < kFreeRateMin) p.rateMs = kFreeRateMin;
        if (p.rateMs > kFreeRateMax) p.rateMs = kFreeRateMax;
      }
      return changed;
    }
    case ArpRow::Range:
      return stepEnum(p.rangeDir, dir);
    case ArpRow::Gate:
      return stepEnum(p.gateMode, dir);
    case ArpRow::Distance:
      return stepEnum(p.distMode, dir);
    default:
      return false;
  }
}

const char* modeShortName(ArpMode m) {
  static const char* const t[] = {"Up", "Down", "UpDown", "Converge", "Diverge", "PinkyUp", "ThumbUp", "Played", "Random"};
  static_assert(sizeof(t) / sizeof(t[0]) == size_t(ArpMode::Count), "short names");
  return size_t(m) < size_t(ArpMode::Count) ? t[size_t(m)] : "?";
}

}  // namespace carmi::ui
