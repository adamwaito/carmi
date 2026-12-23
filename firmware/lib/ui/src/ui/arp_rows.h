#pragma once
// The ARP tab's rows: label, value text, Shift secondary, and editing.
// Mirrors the mockup's `P` table.

#include <cstddef>
#include <cstdint>

#include "engine/params.h"

namespace carmi::ui {

enum class ArpRow : uint8_t { Mode, Rate, Range, Gate, Distance, Octave, Velocity, Retrigger, Swing, Source, Lanes, Count };

const char* rowLabel(ArpRow r);

// Rows whose setting the engine doesn't have yet: shown, but can't be edited.
bool rowBuilt(ArpRow r);

void rowValue(ArpRow r, const LaneParams& p, char* buf, size_t n);

// The Shift secondary shown at the right of the row. Returns false if the row
// has none (in the row's current state). `hint` gets the name used in the
// hint bar (e.g. "SYNC/FREE").
bool rowSecondary(ArpRow r, const LaneParams& p, char* buf, size_t n, const char** hint);

// Step the primary or secondary value by `dir` (+1/-1). `coarse` (encoder
// press-and-turn) takes bigger steps on numeric values. Returns true if the
// value changed.
bool editPrimary(ArpRow r, LaneParams& p, int dir, bool coarse);
bool editSecondary(ArpRow r, LaneParams& p, int dir);

// Short mode names for auto preset names (U01-UpDown).
const char* modeShortName(ArpMode m);

}  // namespace carmi::ui
