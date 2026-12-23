#include "engine/arp_modes.h"

namespace carmi {

namespace {

// Repeat offsets for Range and Direction, e.g. range 3: UP 0,1,2  DOWN 0,-1,-2  BOTH -1,0,1.
size_t rangeOffsets(const LaneParams& p, int* offs) {
  const int r = p.range < limits::kRangeMin ? limits::kRangeMin
                : p.range > limits::kRangeMax ? limits::kRangeMax
                                               : p.range;
  size_t n = 0;
  switch (p.rangeDir) {
    case RangeDir::Down:
      for (int o = 0; o < r; ++o) offs[n++] = -o;
      break;
    case RangeDir::Both:
      for (int o = -((r - 1) / 2); o <= r / 2; ++o) offs[n++] = o;
      break;
    default:
      for (int o = 0; o < r; ++o) offs[n++] = o;
      break;
  }
  return n;
}

// Stable insertion sort by pitch, keeping the first of any duplicate pitch.
size_t sortUnique(NoteVel* a, size_t n) {
  for (size_t i = 1; i < n; ++i) {
    const NoteVel x = a[i];
    size_t j = i;
    while (j > 0 && a[j - 1].note > x.note) {
      a[j] = a[j - 1];
      --j;
    }
    a[j] = x;
  }
  size_t k = 0;
  for (size_t i = 0; i < n; ++i) {
    if (k == 0 || a[k - 1].note != a[i].note) a[k++] = a[i];
  }
  return k;
}

size_t converge(const NoteVel* a, size_t n, NoteVel* out) {
  size_t k = 0;
  if (n == 0) return 0;
  size_t i = 0, j = n - 1;
  while (i <= j) {
    out[k++] = a[i];
    if (i != j) out[k++] = a[j];
    ++i;
    if (j == 0) break;
    --j;
  }
  return k;
}

void reverse(NoteVel* a, size_t n) {
  for (size_t i = 0; i < n / 2; ++i) {
    const NoteVel t = a[i];
    a[i] = a[n - 1 - i];
    a[n - 1 - i] = t;
  }
}

}  // namespace

size_t buildPool(const NoteVel* held, size_t count, const LaneParams& p, KeyScale ks, NoteVel* out) {
  if (count > kMaxHeld) count = kMaxHeld;
  int offs[limits::kRangeMax];
  const size_t nOffs = rangeOffsets(p, offs);
  size_t k = 0;
  for (size_t oi = 0; oi < nOffs; ++oi) {
    const int o = offs[oi];
    for (size_t i = 0; i < count; ++i) {
      const int base = int(held[i].note) + 12 * p.octave;
      int n = base;
      if (o != 0) {
        n = p.distMode == DistMode::Scale ? shiftByDegrees(base, o * p.distance, ks) : base + o * p.distance;
      }
      if (n < 0 || n > 127) continue;
      out[k++] = NoteVel{uint8_t(n), held[i].vel};
    }
  }
  return k;
}

size_t buildSequence(const NoteVel* held, size_t count, const LaneParams& p, KeyScale ks, NoteVel* out) {
  NoteVel a[kMaxPool];
  size_t n = buildPool(held, count, p, ks, a);
  if (n == 0) return 0;

  if (p.mode == ArpMode::Played) {
    for (size_t i = 0; i < n; ++i) out[i] = a[i];
    return n;
  }

  n = sortUnique(a, n);
  size_t k = 0;
  switch (p.mode) {
    case ArpMode::Down:
      for (size_t i = 0; i < n; ++i) out[k++] = a[n - 1 - i];
      break;

    case ArpMode::UpDown:
      // Up then back down without repeating the top or bottom note.
      for (size_t i = 0; i < n; ++i) out[k++] = a[i];
      if (n > 2)
        for (size_t i = n - 2; i >= 1; --i) out[k++] = a[i];
      break;

    case ArpMode::Converge:
      k = converge(a, n, out);
      break;

    case ArpMode::Diverge:
      k = converge(a, n, out);
      reverse(out, k);
      break;

    case ArpMode::PinkyUp:
      // Each note alternates with the top note.
      if (n < 2) {
        out[k++] = a[0];
      } else {
        for (size_t i = 0; i + 1 < n; ++i) {
          out[k++] = a[i];
          out[k++] = a[n - 1];
        }
      }
      break;

    case ArpMode::ThumbUp:
      // The bottom note alternates with each note above it.
      if (n < 2) {
        out[k++] = a[0];
      } else {
        for (size_t i = 1; i < n; ++i) {
          out[k++] = a[0];
          out[k++] = a[i];
        }
      }
      break;

    case ArpMode::Up:
    case ArpMode::Random:
    default:
      for (size_t i = 0; i < n; ++i) out[k++] = a[i];
      break;
  }
  return k;
}

}  // namespace carmi
