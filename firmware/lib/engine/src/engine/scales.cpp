#include "engine/scales.h"

#include <cstddef>

namespace carmi {

namespace {

const Scale kScales[] = {
    {"MAJOR", 7, {0, 2, 4, 5, 7, 9, 11}},
    {"MINOR", 7, {0, 2, 3, 5, 7, 8, 10}},
    {"DORIAN", 7, {0, 2, 3, 5, 7, 9, 10}},
    {"MIXOLYD", 7, {0, 2, 4, 5, 7, 9, 10}},
};
static_assert(sizeof(kScales) / sizeof(kScales[0]) == size_t(ScaleId::Count), "scale table size");

const char* const kKeyNames[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

int floorDiv(int a, int b) {
  int q = a / b;
  if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
  return q;
}

int mod(int a, int b) {
  const int m = a % b;
  return m < 0 ? m + b : m;
}

}  // namespace

const Scale& scale(ScaleId id) {
  const size_t i = size_t(id) < size_t(ScaleId::Count) ? size_t(id) : 0;
  return kScales[i];
}

const char* label(ScaleId id) { return scale(id).label; }

const char* keyName(uint8_t key) { return kKeyNames[key % 12]; }

int shiftByDegrees(int note, int degrees, KeyScale ks) {
  const Scale& sc = scale(ks.scale);
  const int rel = note - int(ks.key % 12);
  const int pc = mod(rel, 12);

  int idx = 0;  // highest scale step at or below pc (snap down)
  for (int i = sc.size - 1; i >= 0; --i) {
    if (sc.steps[i] <= pc) {
      idx = i;
      break;
    }
  }

  const int deg = floorDiv(rel, 12) * sc.size + idx + degrees;
  return int(ks.key % 12) + floorDiv(deg, sc.size) * 12 + sc.steps[mod(deg, sc.size)];
}

}  // namespace carmi
