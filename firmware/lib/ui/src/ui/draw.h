#pragma once
// Drawing helpers on top of Canvas.

#include "ui/canvas.h"

namespace carmi::ui {

enum class Align : uint8_t { Left, Center, Right };

// Text that may contain the arrows ▲ ▼ ◀ ▶ ▸. U8g2's Latin-1 fonts don't have
// them, so they're drawn as small triangles sized to the font.
int richWidth(Canvas& c, const char* s, Font f);
// Returns the x just past the text.
int richText(Canvas& c, int x, int y, const char* s, Font f, Color col, Align a = Align::Left);

void dashedVline(Canvas& c, int x, int y, int h, int on, int off, Color col);

// "C4", "F#3"...
void noteName(int note, char* buf, int n);

}  // namespace carmi::ui
