// Serial terminal characters -> CARMI key and encoder events.
#include <unity.h>

#include "ui/serial_keys.h"

using namespace carmi::ui;

namespace {

struct Out {
  InputEvent ev[16];
  size_t n = 0;
};

Out feed(SerialKeyDecoder& d, const char* s, uint64_t now = 0) {
  Out o;
  for (; *s; ++s) o.n += d.feed(*s, now, o.ev + o.n, 16 - o.n);
  return o;
}

Out poll(SerialKeyDecoder& d, uint64_t now) {
  Out o;
  o.n = d.poll(now, o.ev, 16);
  return o;
}

void expectTap(const Out& o, size_t i, Key k) {
  TEST_ASSERT_TRUE(o.n >= i + 2);
  TEST_ASSERT_EQUAL(int(InputEvent::Type::KeyDown), int(o.ev[i].type));
  TEST_ASSERT_EQUAL(int(k), int(o.ev[i].key));
  TEST_ASSERT_EQUAL(int(InputEvent::Type::KeyUp), int(o.ev[i + 1].type));
  TEST_ASSERT_EQUAL(int(k), int(o.ev[i + 1].key));
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_letters_and_controls_are_taps() {
  SerialKeyDecoder d;
  Out o = feed(d, "mhNs \t\x7f");
  TEST_ASSERT_EQUAL(14, o.n);
  expectTap(o, 0, Key::Mode);
  expectTap(o, 2, Key::Hold);
  expectTap(o, 4, Key::Menu);
  expectTap(o, 6, Key::Shift);
  expectTap(o, 8, Key::Play);
  expectTap(o, 10, Key::Page);
  expectTap(o, 12, Key::Back);
}

void test_enter_as_cr_lf_or_crlf_is_one_ok() {
  SerialKeyDecoder d;
  TEST_ASSERT_EQUAL(2, feed(d, "\r\n").n);
  TEST_ASSERT_EQUAL(2, feed(d, "\r").n);
  Out o = feed(d, "\n");
  TEST_ASSERT_EQUAL(0, o.n);  // the LF of a CR LF split across reads
  TEST_ASSERT_EQUAL(2, feed(d, "\n").n);
  expectTap(feed(d, "x\n"), 0, Key::Ok);
}

void test_arrow_escape_sequences() {
  SerialKeyDecoder d;
  Out o = feed(d, "\x1b[A\x1b[B\x1bOC\x1b[D");
  TEST_ASSERT_EQUAL(8, o.n);
  expectTap(o, 0, Key::Up);
  expectTap(o, 2, Key::Down);
  expectTap(o, 4, Key::Right);
  expectTap(o, 6, Key::Left);
}

void test_other_escape_sequences_are_ignored() {
  SerialKeyDecoder d;
  TEST_ASSERT_EQUAL(0, feed(d, "\x1b[3~\x1b[1;2P").n);
  expectTap(feed(d, "m"), 0, Key::Mode);
}

void test_lone_esc_is_back_after_timeout() {
  SerialKeyDecoder d;
  TEST_ASSERT_EQUAL(0, feed(d, "\x1b", 1000).n);
  TEST_ASSERT_EQUAL(0, poll(d, 1000 + SerialKeyDecoder::kEscTimeoutUs - 1).n);
  Out o = poll(d, 1000 + SerialKeyDecoder::kEscTimeoutUs);
  TEST_ASSERT_EQUAL(2, o.n);
  expectTap(o, 0, Key::Back);
}

void test_esc_then_plain_key_is_back_then_key() {
  SerialKeyDecoder d;
  Out o = feed(d, "\x1bm");
  TEST_ASSERT_EQUAL(4, o.n);
  expectTap(o, 0, Key::Back);
  expectTap(o, 2, Key::Mode);
}

void test_encoder() {
  SerialKeyDecoder d;
  Out o = feed(d, "[]/");
  TEST_ASSERT_EQUAL(4, o.n);
  TEST_ASSERT_EQUAL(int(InputEvent::Type::Turn), int(o.ev[0].type));
  TEST_ASSERT_EQUAL(-1, o.ev[0].delta);
  TEST_ASSERT_EQUAL(1, o.ev[1].delta);
  TEST_ASSERT_EQUAL(int(InputEvent::Type::EncoderDown), int(o.ev[2].type));
  TEST_ASSERT_EQUAL(int(InputEvent::Type::EncoderUp), int(o.ev[3].type));
}

void test_bang_holds_back_long_enough_for_panic() {
  SerialKeyDecoder d;
  Out o = feed(d, "!", 5000);
  TEST_ASSERT_EQUAL(1, o.n);
  TEST_ASSERT_EQUAL(int(InputEvent::Type::KeyDown), int(o.ev[0].type));
  TEST_ASSERT_EQUAL(int(Key::Back), int(o.ev[0].key));
  TEST_ASSERT_EQUAL(0, feed(d, "!", 6000).n);  // already held
  TEST_ASSERT_EQUAL(0, poll(d, 5000 + 700000).n);
  o = poll(d, 5000 + SerialKeyDecoder::kLongPressUs);
  TEST_ASSERT_EQUAL(1, o.n);
  TEST_ASSERT_EQUAL(int(InputEvent::Type::KeyUp), int(o.ev[0].type));
  TEST_ASSERT_EQUAL(int(Key::Back), int(o.ev[0].key));
}

void test_unknown_characters_are_ignored() {
  SerialKeyDecoder d;
  TEST_ASSERT_EQUAL(0, feed(d, "xyz123").n);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_letters_and_controls_are_taps);
  RUN_TEST(test_enter_as_cr_lf_or_crlf_is_one_ok);
  RUN_TEST(test_arrow_escape_sequences);
  RUN_TEST(test_other_escape_sequences_are_ignored);
  RUN_TEST(test_lone_esc_is_back_after_timeout);
  RUN_TEST(test_esc_then_plain_key_is_back_then_key);
  RUN_TEST(test_encoder);
  RUN_TEST(test_bang_holds_back_long_enough_for_panic);
  RUN_TEST(test_unknown_characters_are_ignored);
  return UNITY_END();
}
