// Arp mode ordering, Range/Direction, Distance (CHROM and SCALE), Octave.
#include <unity.h>

#include <initializer_list>

#include "engine/arp_modes.h"
#include "engine/scales.h"

using namespace carmi;

namespace {

KeyScale cMajor() { return KeyScale{0, ScaleId::Major}; }

void expectSeq(const LaneParams& p, std::initializer_list<uint8_t> held, std::initializer_list<uint8_t> expected,
               KeyScale ks = cMajor()) {
  NoteVel h[kMaxHeld];
  size_t n = 0;
  for (uint8_t note : held) h[n++] = NoteVel{note, 100};
  NoteVel out[kMaxSequence];
  const size_t len = buildSequence(h, n, p, ks, out);

  uint8_t got[kMaxSequence];
  for (size_t i = 0; i < len; ++i) got[i] = out[i].note;
  uint8_t want[kMaxSequence];
  size_t w = 0;
  for (uint8_t note : expected) want[w++] = note;

  TEST_ASSERT_EQUAL_UINT32_MESSAGE(w, len, "sequence length");
  if (w) TEST_ASSERT_EQUAL_UINT8_ARRAY(want, got, w);
}

LaneParams mode(ArpMode m) {
  LaneParams p;
  p.mode = m;
  return p;
}

}  // namespace

void setUp() {}
void tearDown() {}

// --- modes over C E G (and C E G B) ---------------------------------------

void test_up() { expectSeq(mode(ArpMode::Up), {64, 60, 67}, {60, 64, 67}); }
void test_down() { expectSeq(mode(ArpMode::Down), {64, 60, 67}, {67, 64, 60}); }

void test_up_down_skips_repeated_ends() {
  expectSeq(mode(ArpMode::UpDown), {60, 64, 67}, {60, 64, 67, 64});
  expectSeq(mode(ArpMode::UpDown), {60, 64, 67, 71}, {60, 64, 67, 71, 67, 64});
  expectSeq(mode(ArpMode::UpDown), {60, 64}, {60, 64});
}

void test_converge() {
  expectSeq(mode(ArpMode::Converge), {60, 64, 67}, {60, 67, 64});
  expectSeq(mode(ArpMode::Converge), {60, 64, 67, 71}, {60, 71, 64, 67});
}

void test_diverge() {
  expectSeq(mode(ArpMode::Diverge), {60, 64, 67}, {64, 67, 60});
  expectSeq(mode(ArpMode::Diverge), {60, 64, 67, 71}, {67, 64, 71, 60});
}

void test_pinky_up() { expectSeq(mode(ArpMode::PinkyUp), {60, 64, 67}, {60, 67, 64, 67}); }
void test_thumb_up() { expectSeq(mode(ArpMode::ThumbUp), {60, 64, 67}, {60, 64, 60, 67}); }

void test_played_keeps_played_order() { expectSeq(mode(ArpMode::Played), {64, 60, 67}, {64, 60, 67}); }

void test_played_with_range_repeats_in_played_order() {
  LaneParams p = mode(ArpMode::Played);
  p.range = 2;
  expectSeq(p, {64, 60, 67}, {64, 60, 67, 76, 72, 79});
}

void test_random_pool_is_sorted() { expectSeq(mode(ArpMode::Random), {67, 60, 64}, {60, 64, 67}); }

void test_single_note_every_mode() {
  for (int m = 0; m < int(ArpMode::Count); ++m) expectSeq(mode(ArpMode(m)), {60}, {60});
}

void test_no_notes() { expectSeq(mode(ArpMode::Up), {}, {}); }

void test_duplicate_pitches_collapse() {
  LaneParams p = mode(ArpMode::Up);
  p.range = 2;
  p.distance = 7;  // G repeats a fifth up = 74, E -> 71, C -> 67 (already held)
  expectSeq(p, {60, 64, 67}, {60, 64, 67, 71, 74});
}

// --- Range and Direction ----------------------------------------------------

void test_range_up() {
  LaneParams p = mode(ArpMode::Up);
  p.range = 2;
  expectSeq(p, {60, 64, 67}, {60, 64, 67, 72, 76, 79});
}

void test_range_down() {
  LaneParams p = mode(ArpMode::Up);
  p.range = 2;
  p.rangeDir = RangeDir::Down;
  expectSeq(p, {60, 64, 67}, {48, 52, 55, 60, 64, 67});
}

void test_range_both_odd() {
  LaneParams p = mode(ArpMode::Up);
  p.range = 3;
  p.rangeDir = RangeDir::Both;
  expectSeq(p, {60, 67}, {48, 55, 60, 67, 72, 79});
}

void test_range_both_even_leans_up() {
  LaneParams p = mode(ArpMode::Up);
  p.range = 4;
  p.rangeDir = RangeDir::Both;  // offsets -1, 0, +1, +2
  expectSeq(p, {60}, {48, 60, 72, 84});
}

// --- Distance ---------------------------------------------------------------

void test_negative_distance() {
  LaneParams p = mode(ArpMode::Up);
  p.range = 3;
  p.distance = -5;
  expectSeq(p, {60}, {50, 55, 60});
}

void test_scale_distance_stays_in_key() {
  LaneParams p = mode(ArpMode::Up);
  p.range = 2;
  p.distance = 2;  // up two scale degrees
  p.distMode = DistMode::Scale;
  // C E G -> E G B
  expectSeq(p, {60, 64, 67}, {60, 64, 67, 71});
}

void test_scale_distance_keeps_held_off_scale_note() {
  LaneParams p = mode(ArpMode::Up);
  p.range = 2;
  p.distance = 7;
  p.distMode = DistMode::Scale;
  // C# is played as-is; its repeat snaps into C major an octave up.
  expectSeq(p, {61}, {61, 72});
}

void test_scale_distance_other_key() {
  LaneParams p = mode(ArpMode::Up);
  p.range = 3;
  p.distance = 1;
  p.distMode = DistMode::Scale;
  // D minor from A: A, Bb, C
  expectSeq(p, {69}, {69, 70, 72}, KeyScale{2, ScaleId::Minor});
}

// --- Octave and MIDI range --------------------------------------------------

void test_octave_shifts_output() {
  LaneParams p = mode(ArpMode::Up);
  p.octave = -1;
  expectSeq(p, {60, 64, 67}, {48, 52, 55});
}

void test_out_of_range_notes_dropped() {
  LaneParams p = mode(ArpMode::Up);
  p.range = 3;
  p.distance = 12;
  expectSeq(p, {100, 110}, {100, 110, 112, 122, 124});  // 134 dropped
  p.octave = 3;
  expectSeq(p, {100}, {});
}

// --- shiftByDegrees ---------------------------------------------------------

void test_shift_by_degrees() {
  TEST_ASSERT_EQUAL_INT(72, shiftByDegrees(60, 7, cMajor()));
  TEST_ASSERT_EQUAL_INT(59, shiftByDegrees(60, -1, cMajor()));
  TEST_ASSERT_EQUAL_INT(48, shiftByDegrees(60, -7, cMajor()));
  TEST_ASSERT_EQUAL_INT(60, shiftByDegrees(59, 1, cMajor()));
  TEST_ASSERT_EQUAL_INT(62, shiftByDegrees(61, 1, cMajor()));  // C# snaps to C, then up to D
  TEST_ASSERT_EQUAL_INT(62, shiftByDegrees(61, 1, KeyScale{2, ScaleId::Major}));  // C# is in D major
  TEST_ASSERT_EQUAL_INT(-1, shiftByDegrees(0, -1, cMajor()));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_up);
  RUN_TEST(test_down);
  RUN_TEST(test_up_down_skips_repeated_ends);
  RUN_TEST(test_converge);
  RUN_TEST(test_diverge);
  RUN_TEST(test_pinky_up);
  RUN_TEST(test_thumb_up);
  RUN_TEST(test_played_keeps_played_order);
  RUN_TEST(test_played_with_range_repeats_in_played_order);
  RUN_TEST(test_random_pool_is_sorted);
  RUN_TEST(test_single_note_every_mode);
  RUN_TEST(test_no_notes);
  RUN_TEST(test_duplicate_pitches_collapse);
  RUN_TEST(test_range_up);
  RUN_TEST(test_range_down);
  RUN_TEST(test_range_both_odd);
  RUN_TEST(test_range_both_even_leans_up);
  RUN_TEST(test_negative_distance);
  RUN_TEST(test_scale_distance_stays_in_key);
  RUN_TEST(test_scale_distance_keeps_held_off_scale_note);
  RUN_TEST(test_scale_distance_other_key);
  RUN_TEST(test_octave_shifts_output);
  RUN_TEST(test_out_of_range_notes_dropped);
  RUN_TEST(test_shift_by_degrees);
  return UNITY_END();
}
