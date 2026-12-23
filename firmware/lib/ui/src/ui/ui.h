#pragma once
// lib/ui: screens, navigation and key/encoder handling. Hardware-free: it draws
// through ui::Canvas and talks to the engine only through EngineCommand /
// EngineSnapshot, so it runs on the device (core 1), in the desktop simulator,
// and in native tests.

#include "ui/app.h"
#include "ui/canvas.h"
#include "ui/draw.h"
#include "ui/input.h"
#include "ui/palette.h"
