// USB keyboard reports -> CARMI key and encoder events.
#include <unity.h>

#include <initializer_list>

#include "ui/hid_keys.h"

using namespace carmi::ui;

namespace {

struct Out {
  InputEvent ev[16];
  size_t n = 0;
};

Out feed(HidKeyboardDecoder& d, uint8_t mods, std::initializer_list<uint8_t> keys) {
  uint8_t r[8] = {mods, 0};
  size_t i = 2;
  for (uint8_t k : keys) r[i++] = k;
  Out o;
  o.n = d.feed(r, sizeof r, o.ev, 16);
  return o;
}

void expectKey(const InputEvent& e, InputEvent::Type t, Key k) {
  TEST_ASSERT_EQUAL(int(t), int(e.type));
  TEST_ASSERT_EQUAL(int(k), int(e.key));
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_f13_to_f24_are_the_grid() {
  HidKeyboardDecoder d;
  for (int i = 0; i < 12; ++i) {
    Out o = feed(d, 0, {uint8_t(0x68 + i)});
    TEST_ASSERT_EQUAL(1, o.n);
    expectKey(o.ev[0], InputEvent::Type::KeyDown, Key(i));
    o = feed(d, 0, {});
    TEST_ASSERT_EQUAL(1, o.n);
    expectKey(o.ev[0], InputEvent::Type::KeyUp, Key(i));
  }
}

void test_mockup_shortcuts() {
  HidKeyboardDecoder d;
  Out o = feed(d, 0, {0x52, 0x2C});  // Up and Space together
  TEST_ASSERT_EQUAL(2, o.n);
  expectKey(o.ev[0], InputEvent::Type::KeyDown, Key::Up);
  expectKey(o.ev[1], InputEvent::Type::KeyDown, Key::Play);
  o = feed(d, 0, {0x2C});  // Up released, Space still held: no repeat
  TEST_ASSERT_EQUAL(1, o.n);
  expectKey(o.ev[0], InputEvent::Type::KeyUp, Key::Up);
}

void test_shift_modifier() {
  HidKeyboardDecoder d;
  Out o = feed(d, 0x02, {});
  TEST_ASSERT_EQUAL(1, o.n);
  expectKey(o.ev[0], InputEvent::Type::KeyDown, Key::Shift);
  o = feed(d, 0x20, {0x4F});  // switching to right Shift isn't a new press
  TEST_ASSERT_EQUAL(1, o.n);
  expectKey(o.ev[0], InputEvent::Type::KeyDown, Key::Right);
  o = feed(d, 0, {});
  TEST_ASSERT_EQUAL(2, o.n);
  expectKey(o.ev[0], InputEvent::Type::KeyUp, Key::Right);
  expectKey(o.ev[1], InputEvent::Type::KeyUp, Key::Shift);
}

void test_encoder_keys() {
  HidKeyboardDecoder d;
  Out o = feed(d, 0, {0x30});  // ]
  TEST_ASSERT_EQUAL(1, o.n);
  TEST_ASSERT_EQUAL(int(InputEvent::Type::Turn), int(o.ev[0].type));
  TEST_ASSERT_EQUAL(1, o.ev[0].delta);
  o = feed(d, 0, {});  // release: nothing
  TEST_ASSERT_EQUAL(0, o.n);
  o = feed(d, 0, {0x2F});  // [
  TEST_ASSERT_EQUAL(-1, o.ev[0].delta);
  feed(d, 0, {});
  o = feed(d, 0, {0x38});  // / held
  TEST_ASSERT_EQUAL(int(InputEvent::Type::EncoderDown), int(o.ev[0].type));
  o = feed(d, 0, {0x38, 0x30});  // turn while pushed
  TEST_ASSERT_EQUAL(1, o.n);
  TEST_ASSERT_EQUAL(int(InputEvent::Type::Turn), int(o.ev[0].type));
  o = feed(d, 0, {});
  TEST_ASSERT_EQUAL(1, o.n);
  TEST_ASSERT_EQUAL(int(InputEvent::Type::EncoderUp), int(o.ev[0].type));
}

void test_unknown_keys_and_rollover_ignored() {
  HidKeyboardDecoder d;
  TEST_ASSERT_EQUAL(0, feed(d, 0, {0x04}).n);  // A
  feed(d, 0, {0x52});
  TEST_ASSERT_EQUAL(0, feed(d, 0, {0x01, 0x01, 0x01, 0x01, 0x01, 0x01}).n);  // rollover: no change
  Out o = feed(d, 0, {});
  TEST_ASSERT_EQUAL(1, o.n);
  expectKey(o.ev[0], InputEvent::Type::KeyUp, Key::Up);
  uint8_t shortReport[2] = {0, 0};
  InputEvent ev[4];
  TEST_ASSERT_EQUAL(0, d.feed(shortReport, 2, ev, 4));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_f13_to_f24_are_the_grid);
  RUN_TEST(test_mockup_shortcuts);
  RUN_TEST(test_shift_modifier);
  RUN_TEST(test_encoder_keys);
  RUN_TEST(test_unknown_keys_and_rollover_ignored);
  return UNITY_END();
}
