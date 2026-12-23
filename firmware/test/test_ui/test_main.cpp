// ARP tab key handling, edits sent to the engine, Shift layer, and drawing
// (through a fake canvas that records text).
#include <unity.h>

#include <cstring>
#include <string>
#include <vector>

#include "ui/ui.h"

using namespace carmi;
using namespace carmi::ui;

namespace {

struct FakeCanvas : Canvas {
  std::vector<std::string> texts;
  int width() const override { return 320; }
  int height() const override { return 240; }
  void fill(Color) override {}
  void fillRect(int, int, int, int, Color) override {}
  void drawRect(int, int, int, int, Color) override {}
  void hline(int, int, int, Color) override {}
  void vline(int, int, int, Color) override {}
  void pixel(int, int, Color) override {}
  void fillTriangle(int, int, int, int, int, int, Color) override {}
  void text(int, int, const char* s, Font, Color) override { texts.emplace_back(s); }
  int textWidth(const char* s, Font) override { return 6 * int(strlen(s)); }
  int fontHeight(Font) override { return 10; }
  void setClip(int, int, int, int) override {}
  void clearClip() override {}

  bool has(const char* s) const {
    for (const auto& t : texts)
      if (t.find(s) != std::string::npos) return true;
    return false;
  }
};

App makeApp() {
  AppInit init;
  init.lanes[1].source = NoteSource::Off;
  return App(init);
}

void tap(App& a, Key k, uint64_t t = 0) {
  a.handle(InputEvent::down(k), t);
  a.handle(InputEvent::up(k), t);
}

std::vector<EngineCommand> drain(App& a) {
  std::vector<EngineCommand> out;
  EngineCommand c;
  while (a.popCommand(c)) out.push_back(c);
  return out;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_starts_on_arp_mode_row() {
  App a = makeApp();
  TEST_ASSERT_EQUAL(int(Tab::Arp), int(a.tab()));
  TEST_ASSERT_EQUAL(int(ArpRow::Mode), int(a.selectedRow()));
  TEST_ASSERT_EQUAL(0, a.lane());
}

void test_rows_wrap() {
  App a = makeApp();
  tap(a, Key::Up);
  TEST_ASSERT_EQUAL(int(ArpRow::Lanes), int(a.selectedRow()));
  tap(a, Key::Down);
  tap(a, Key::Down);
  TEST_ASSERT_EQUAL(int(ArpRow::Rate), int(a.selectedRow()));
}

void test_right_edits_and_sends_lane() {
  App a = makeApp();
  tap(a, Key::Right);
  auto cmds = drain(a);
  TEST_ASSERT_EQUAL(1, cmds.size());
  TEST_ASSERT_EQUAL(int(EngineCommand::Type::SetLane), int(cmds[0].type));
  TEST_ASSERT_EQUAL(0, cmds[0].lane);
  TEST_ASSERT_EQUAL(int(ArpMode::Down), int(cmds[0].params.mode));
  // At the end of the list: no change, nothing sent.
  for (int i = 0; i < 20; ++i) tap(a, Key::Right);
  drain(a);
  tap(a, Key::Right);
  TEST_ASSERT_EQUAL(0, drain(a).size());
  TEST_ASSERT_EQUAL(int(ArpMode::Random), int(a.laneParams(0).mode));
}

void test_shift_held_edits_secondary() {
  App a = makeApp();
  tap(a, Key::Down);  // Rate
  a.handle(InputEvent::down(Key::Shift), 0);
  TEST_ASSERT_TRUE(a.shift());
  tap(a, Key::Right);
  TEST_ASSERT_EQUAL(int(RateSync::Free), int(a.laneParams(0).rateSync));
  TEST_ASSERT_EQUAL(int(Rate::Sixteenth), int(a.laneParams(0).rate));
  a.handle(InputEvent::up(Key::Shift), 0);
  TEST_ASSERT_FALSE(a.shift());  // used, so releasing doesn't latch
  tap(a, Key::Right);           // now edits the FREE rate in ms
  TEST_ASSERT_EQUAL_UINT16(190, a.laneParams(0).rateMs);
}

void test_shift_tap_latches_for_one_key() {
  App a = makeApp();
  tap(a, Key::Down);  // Rate
  tap(a, Key::Shift);
  TEST_ASSERT_TRUE(a.shift());
  tap(a, Key::Right);
  TEST_ASSERT_EQUAL(int(RateSync::Free), int(a.laneParams(0).rateSync));
  TEST_ASSERT_FALSE(a.shift());
}

void test_unbuilt_rows_dont_edit() {
  App a = makeApp();
  for (int i = 0; i < int(ArpRow::Velocity); ++i) tap(a, Key::Down);
  TEST_ASSERT_EQUAL(int(ArpRow::Velocity), int(a.selectedRow()));
  tap(a, Key::Right);
  TEST_ASSERT_EQUAL(0, drain(a).size());
}

void test_encoder_turn_and_coarse() {
  App a = makeApp();
  for (int i = 0; i < 3; ++i) tap(a, Key::Down);  // Gate
  a.handle(InputEvent::turn(2), 0);
  TEST_ASSERT_EQUAL_UINT8(60, a.laneParams(0).gate);
  a.handle(InputEvent::encoderDown(), 0);
  a.handle(InputEvent::turn(1), 0);  // press and turn: coarse
  a.handle(InputEvent::encoderUp(), 0);
  TEST_ASSERT_EQUAL_UINT8(85, a.laneParams(0).gate);
  TEST_ASSERT_EQUAL(3, drain(a).size());
}

void test_shift_mode_switches_lane() {
  App a = makeApp();
  a.handle(InputEvent::down(Key::Shift), 0);
  tap(a, Key::Mode);
  a.handle(InputEvent::up(Key::Shift), 0);
  TEST_ASSERT_EQUAL(1, a.lane());
  tap(a, Key::Right);
  auto cmds = drain(a);
  TEST_ASSERT_EQUAL(1, cmds.size());
  TEST_ASSERT_EQUAL(1, cmds[0].lane);
}

void test_play_toggles_transport() {
  App a = makeApp();
  tap(a, Key::Play);
  auto cmds = drain(a);
  TEST_ASSERT_EQUAL(int(EngineCommand::Type::Start), int(cmds[0].type));
  EngineSnapshot s;
  s.playing = true;
  a.setSnapshot(s);
  tap(a, Key::Play);
  cmds = drain(a);
  TEST_ASSERT_EQUAL(int(EngineCommand::Type::Stop), int(cmds[0].type));
}

void test_back_and_page_move_between_tabs() {
  App a = makeApp();
  tap(a, Key::Back);
  TEST_ASSERT_EQUAL(int(Tab::Patch), int(a.tab()));
  tap(a, Key::Back);  // nothing before PATCH
  TEST_ASSERT_EQUAL(int(Tab::Patch), int(a.tab()));
  for (int i = 0; i < 10; ++i) tap(a, Key::Page);
  TEST_ASSERT_EQUAL(int(Tab::Chord), int(a.tab()));
}

void test_long_press_back_is_panic() {
  App a = makeApp();
  a.handle(InputEvent::down(Key::Back), 0);
  a.update(App::kLongPressUs - 1);
  TEST_ASSERT_EQUAL(0, drain(a).size());
  a.update(App::kLongPressUs);
  auto cmds = drain(a);
  TEST_ASSERT_EQUAL(1, cmds.size());
  TEST_ASSERT_EQUAL(int(EngineCommand::Type::Panic), int(cmds[0].type));
  a.update(App::kLongPressUs * 3);  // only once per press
  TEST_ASSERT_EQUAL(0, drain(a).size());
  a.handle(InputEvent::up(Key::Back), App::kLongPressUs * 3);
}

void test_row_values() {
  LaneParams p;
  char b[16];
  rowValue(ArpRow::Distance, p, b, sizeof b);
  TEST_ASSERT_EQUAL_STRING("+12", b);
  p.distance = 0;
  rowValue(ArpRow::Distance, p, b, sizeof b);
  TEST_ASSERT_EQUAL_STRING("0", b);
  p.octave = -2;
  rowValue(ArpRow::Octave, p, b, sizeof b);
  TEST_ASSERT_EQUAL_STRING("-2", b);
  p.gateMode = GateMode::Fixed;
  rowValue(ArpRow::Gate, p, b, sizeof b);
  TEST_ASSERT_EQUAL_STRING("120MS", b);
  p.gateMode = GateMode::Legato;
  rowValue(ArpRow::Gate, p, b, sizeof b);
  TEST_ASSERT_EQUAL_STRING("LEGATO", b);
  TEST_ASSERT_FALSE(editPrimary(ArpRow::Gate, p, 1, false));  // LEGATO has no value to change
  p.mode = ArpMode::UpDown;
  rowValue(ArpRow::Mode, p, b, sizeof b);
  TEST_ASSERT_EQUAL_STRING("UP DOWN", b);
  TEST_ASSERT_FALSE(rowSecondary(ArpRow::Mode, p, b, sizeof b, nullptr));
  p.mode = ArpMode::Random;
  p.seed = 7;
  TEST_ASSERT_TRUE(rowSecondary(ArpRow::Mode, p, b, sizeof b, nullptr));
  TEST_ASSERT_EQUAL_STRING("S07", b);
}

void test_draw_arp_tab() {
  App a = makeApp();
  FakeCanvas c;
  a.draw(c, 0);
  TEST_ASSERT_TRUE(c.has("ARP1"));
  TEST_ASSERT_TRUE(c.has("PATCH"));
  TEST_ASSERT_TRUE(c.has("Note Source"));
  TEST_ASSERT_TRUE(c.has("1/16"));
  TEST_ASSERT_TRUE(c.has("PREVIEW"));
  TEST_ASSERT_TRUE(c.has("U01-Up"));
  TEST_ASSERT_TRUE(c.has("STOP"));
  TEST_ASSERT_FALSE(a.needsRedraw(0));
}

void test_draw_with_held_notes_and_every_state() {
  App a = makeApp();
  EngineSnapshot s;
  s.playing = true;
  s.tick = 200;
  s.lanes[0].heldCount = 3;
  s.lanes[0].held[0] = NoteVel{64, 100};
  s.lanes[0].held[1] = NoteVel{60, 90};
  s.lanes[0].held[2] = NoteVel{67, 80};
  s.lanes[0].position = 9;
  s.lanes[0].restartPending = false;
  a.setSnapshot(s);
  // Walk every mode, then FREE, FIXED and LEGATO, drawing each.
  for (int m = 0; m < int(ArpMode::Count); ++m) {
    FakeCanvas c;
    a.draw(c, 0);
    TEST_ASSERT_TRUE(c.has("HELD"));
    TEST_ASSERT_TRUE(c.has("E4 C4 G4"));
    tap(a, Key::Right);
  }
  tap(a, Key::Down);
  a.handle(InputEvent::down(Key::Shift), 0);
  tap(a, Key::Right);  // FREE
  tap(a, Key::Down);
  tap(a, Key::Down);
  tap(a, Key::Right);  // FIXED gate
  a.handle(InputEvent::up(Key::Shift), 0);
  FakeCanvas c;
  a.draw(c, 0);
  TEST_ASSERT_TRUE(c.has("FREE"));
  TEST_ASSERT_TRUE(c.has("MS"));
  for (int t = 0; t < int(Tab::Count); ++t) {
    tap(a, Key::Page);
    FakeCanvas c2;
    a.draw(c2, 0);
  }
  TEST_ASSERT_TRUE(c.texts.size() > 20);
}

void test_toast_expires() {
  App a = makeApp();
  tap(a, Key::Menu, 0);
  TEST_ASSERT_EQUAL_STRING("MENU: NOT BUILT", a.toast());
  FakeCanvas c;
  a.draw(c, 0);
  TEST_ASSERT_TRUE(c.has("MENU: NOT BUILT"));
  a.update(App::kToastUs);
  TEST_ASSERT_EQUAL_STRING("", a.toast());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_starts_on_arp_mode_row);
  RUN_TEST(test_rows_wrap);
  RUN_TEST(test_right_edits_and_sends_lane);
  RUN_TEST(test_shift_held_edits_secondary);
  RUN_TEST(test_shift_tap_latches_for_one_key);
  RUN_TEST(test_unbuilt_rows_dont_edit);
  RUN_TEST(test_encoder_turn_and_coarse);
  RUN_TEST(test_shift_mode_switches_lane);
  RUN_TEST(test_play_toggles_transport);
  RUN_TEST(test_back_and_page_move_between_tabs);
  RUN_TEST(test_long_press_back_is_panic);
  RUN_TEST(test_row_values);
  RUN_TEST(test_draw_arp_tab);
  RUN_TEST(test_draw_with_held_notes_and_every_state);
  RUN_TEST(test_toast_expires);
  return UNITY_END();
}
