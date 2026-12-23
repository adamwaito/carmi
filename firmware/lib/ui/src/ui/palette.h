#pragma once
// The fixed-meaning palette from docs/display.md, plus the few chrome shades
// the mockup uses (header bar, selected row).

#include "ui/canvas.h"

namespace carmi::ui::pal {

constexpr Color bg = 0x0000;
constexpr Color text = rgb(0xf2, 0xf2, 0xf2);
constexpr Color dim = rgb(0x8f, 0x89, 0x97);
constexpr Color cyan = rgb(0x5e, 0xf2, 0xf2);
constexpr Color magenta = rgb(0xe4, 0x4c, 0xf0);
constexpr Color laneA = rgb(0xff, 0x5a, 0x5a);
constexpr Color laneB = rgb(0xff, 0xd2, 0x3f);
constexpr Color root = rgb(0x7e, 0xe0, 0x8a);
constexpr Color off = rgb(0x6e, 0x68, 0x76);
constexpr Color grid = rgb(0x34, 0x31, 0x3a);
constexpr Color gridStrong = rgb(0x4a, 0x46, 0x52);
constexpr Color white = 0xFFFF;

// Chrome (mockup values, not in the display.md palette yet).
constexpr Color header = rgb(0x2a, 0x29, 0x2e);
constexpr Color selRow = rgb(0xf4, 0xf4, 0xf4);
constexpr Color selText = rgb(0x11, 0x11, 0x11);
constexpr Color selSecondary = rgb(0x7b, 0x75, 0x82);
constexpr Color gridFaint = rgb(0x2a, 0x28, 0x2f);
constexpr Color octaveLine = rgb(0x2e, 0x2b, 0x33);
constexpr Color axisLabel = rgb(0x6f, 0x69, 0x76);

inline Color lane(int i) { return i == 0 ? laneA : laneB; }

}  // namespace carmi::ui::pal
