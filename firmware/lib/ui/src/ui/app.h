#pragma once
// The UI: owns what's on screen and a mirror of the editable settings.
// Every edit is sent to the engine as an EngineCommand; what's playing comes
// back as an EngineSnapshot. No hardware, no engine internals.
//
//   app.handle(event, now);        // keys and encoder
//   app.setSnapshot(snapshot);     // latest engine state
//   app.update(now);               // long presses, timeouts
//   while (app.popCommand(cmd))    // to the engine
//   if (app.needsRedraw(now)) app.draw(canvas, now);

#include <cstdint>

#include "engine/control.h"
#include "engine/params.h"
#include "engine/ring_buffer.h"
#include "engine/scales.h"
#include "ui/arp_rows.h"
#include "ui/canvas.h"
#include "ui/input.h"

namespace carmi::ui {

enum class Tab : uint8_t { Patch, Arp, Steps, Velo, Chord, Count };

struct AppInit {
  LaneParams lanes[2];
  uint16_t tempo = 1200;
  KeyScale keyScale;
};

class App {
 public:
  static constexpr int kWidth = 320;
  static constexpr int kHeight = 240;
  static constexpr uint64_t kLongPressUs = 700000;
  static constexpr uint64_t kToastUs = 1000000;

  explicit App(const AppInit& init);

  void handle(const InputEvent& e, uint64_t nowUs);
  void update(uint64_t nowUs);
  void setSnapshot(const EngineSnapshot& s);

  bool needsRedraw(uint64_t nowUs) const;
  void draw(Canvas& c, uint64_t nowUs);

  bool popCommand(EngineCommand& c) { return out_.pop(c); }

  // State, for tests and the simulator's title bar.
  Tab tab() const { return tab_; }
  int lane() const { return lane_; }
  ArpRow selectedRow() const { return ArpRow(sel_); }
  bool shift() const { return shiftHeld_ || shiftLatched_; }
  const LaneParams& laneParams(int i) const { return lanes_[i & 1]; }
  const char* toast() const { return toast_; }

 private:
  void press(Key k, bool repeat, uint64_t nowUs);
  void editRow(int dir, bool secondary, bool coarse);
  void sendLane();
  void showToast(const char* msg, uint64_t nowUs);

  void drawHeader(Canvas& c);
  void drawTabs(Canvas& c);
  void drawShiftBadge(Canvas& c);
  void drawArpList(Canvas& c);
  void drawPreview(Canvas& c);
  void drawPlaceholder(Canvas& c);
  void drawHints(Canvas& c);
  void drawToast(Canvas& c, uint64_t nowUs);

  LaneParams lanes_[2];
  KeyScale keyScale_;
  EngineSnapshot snap_;

  Tab tab_ = Tab::Arp;
  int lane_ = 0;
  int sel_ = 0;

  bool shiftHeld_ = false;
  bool shiftLatched_ = false;
  bool shiftUsed_ = false;  // another key was pressed while Shift was held

  bool backDown_ = false;
  bool backLongFired_ = false;
  uint64_t backDownUs_ = 0;

  bool encDown_ = false;
  bool encTurned_ = false;

  char toast_[24] = {};
  uint64_t toastUntilUs_ = 0;

  bool dirty_ = true;
  RingBuffer<EngineCommand, 64> out_;
};

}  // namespace carmi::ui
