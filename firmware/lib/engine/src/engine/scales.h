#pragma once
// Key and scale tables, and moving a note by scale degrees (Distance SCALE).

#include <cstdint>

namespace carmi {

enum class ScaleId : uint8_t { Major, Minor, Dorian, Mixolydian, Count };

struct Scale {
  const char* label;  // on-screen label
  uint8_t size;       // notes per octave
  uint8_t steps[12];  // semitones above the key, ascending, steps[0] == 0
};

const Scale& scale(ScaleId id);
const char* label(ScaleId id);

struct KeyScale {
  uint8_t key = 0;  // 0 = C ... 11 = B
  ScaleId scale = ScaleId::Major;
};

// Move `note` by `degrees` scale degrees. A note outside the scale is first
// snapped down to the nearest scale note, so the result is always in key.
int shiftByDegrees(int note, int degrees, KeyScale ks);

// "C", "C#", ... "B".
const char* keyName(uint8_t key);

}  // namespace carmi
