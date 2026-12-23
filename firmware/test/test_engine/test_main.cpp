// Engine timing, gates, transport, pass-through and note tracking.
#include <unity.h>

#include <vector>

#include "engine/engine.h"

using namespace carmi;

namespace {

struct Ev {
  uint64_t t;
  MidiMsg m;
};

constexpr uint64_t kStep16At120 = 125000;  // a 1/16 at 120 BPM, in µs

struct Rig {
  Engine e;
  std::vector<Ev> evs;
  uint64_t now = 0;

  void in(const MidiMsg& m) { e.midiIn(m, now); }
  void on(uint8_t note, uint8_t vel = 100, uint8_t ch = 0) { in(MidiMsg::noteOn(ch, note, vel)); }
  void off(uint8_t note, uint8_t ch = 0) { in(MidiMsg::noteOff(ch, note)); }

  // Advance to `t` inclusive, updating every `res` µs and logging output.
  void runTo(uint64_t t, uint64_t res = 10) {
    for (;;) {
      e.update(now);
      MidiMsg m;
      while (e.popOutput(m)) evs.push_back(Ev{now, m});
      if (now >= t) break;
      now = (now + res > t) ? t : now + res;
    }
  }

  std::vector<Ev> ons() const {
    std::vector<Ev> r;
    for (const Ev& ev : evs)
      if (ev.m.type() == midi::kNoteOn) r.push_back(ev);
    return r;
  }
  std::vector<Ev> offs() const {
    std::vector<Ev> r;
    for (const Ev& ev : evs)
      if (ev.m.type() == midi::kNoteOff) r.push_back(ev);
    return r;
  }
};

void expectOn(const Ev& ev, uint64_t t, uint8_t note, uint8_t ch = 0) {
  TEST_ASSERT_EQUAL_HEX8(midi::kNoteOn | ch, ev.m.status);
  TEST_ASSERT_EQUAL_UINT8(note, ev.m.data1);
  TEST_ASSERT_EQUAL_UINT64(t, ev.t);
}

void expectOff(const Ev& ev, uint64_t t, uint8_t note, uint8_t ch = 0) {
  TEST_ASSERT_EQUAL_HEX8(midi::kNoteOff | ch, ev.m.status);
  TEST_ASSERT_EQUAL_UINT8(note, ev.m.data1);
  TEST_ASSERT_EQUAL_UINT64(t, ev.t);
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_sixteenths_at_120() {
  Rig r;
  r.e.start(0);
  r.on(60);
  r.on(64);
  r.on(67);
  r.runTo(4 * kStep16At120 - 1);
  auto ons = r.ons();
  TEST_ASSERT_EQUAL(4, ons.size());
  expectOn(ons[0], 0, 60);
  expectOn(ons[1], kStep16At120, 64);
  expectOn(ons[2], 2 * kStep16At120, 67);
  expectOn(ons[3], 3 * kStep16At120, 60);
  auto offs = r.offs();
  TEST_ASSERT_EQUAL(4, offs.size());
  expectOff(offs[0], kStep16At120 / 2, 60);  // 50% gate
  expectOff(offs[1], kStep16At120 * 3 / 2, 64);
}

void test_velocity_follows_played_note() {
  Rig r;
  r.e.start(0);
  r.on(60, 33);
  r.runTo(10);
  TEST_ASSERT_EQUAL_UINT8(33, r.ons()[0].m.data2);
}

void test_late_note_waits_for_the_grid() {
  Rig r;
  r.e.start(0);
  r.runTo(30000);
  r.on(60);
  r.runTo(kStep16At120 + 100);
  auto ons = r.ons();
  TEST_ASSERT_EQUAL(1, ons.size());
  expectOn(ons[0], kStep16At120, 60);
}

void test_rates() {
  struct Case {
    Rate rate;
    uint64_t second;  // time of the second step at 120 BPM
  } cases[] = {
      {Rate::Quarter, 500000},          {Rate::Eighth, 250000},
      {Rate::EighthTriplet, 166666},    {Rate::Sixteenth, 125000},
      {Rate::SixteenthTriplet, 83333},  {Rate::ThirtySecond, 62500},
  };
  for (const Case& c : cases) {
    Rig r;
    r.e.lane(0).rate = c.rate;
    r.e.start(0);
    r.on(60);
    r.runTo(c.second, 1);
    auto ons = r.ons();
    TEST_ASSERT_EQUAL_MESSAGE(2, ons.size(), label(c.rate));
    TEST_ASSERT_EQUAL_UINT64_MESSAGE(c.second, ons[1].t, label(c.rate));
  }
}

void test_tempo() {
  Rig r;
  r.e.setTempo(600);  // 60 BPM: a 1/16 is 250 ms
  r.e.start(0);
  r.on(60);
  r.runTo(500000);
  auto ons = r.ons();
  TEST_ASSERT_EQUAL(3, ons.size());
  TEST_ASSERT_EQUAL_UINT64(250000, ons[1].t);
  TEST_ASSERT_EQUAL_UINT64(500000, ons[2].t);
}

void test_tempo_change_mid_bar_does_not_jump() {
  Rig r;
  r.e.start(0);
  r.on(60);
  r.runTo(kStep16At120 + 10);  // step 1 has fired
  r.e.setTempo(600);
  r.runTo(kStep16At120 + 260000);
  auto ons = r.ons();
  TEST_ASSERT_EQUAL(3, ons.size());
  // 24 ticks at 60 BPM after tick 24 = 250 ms later.
  TEST_ASSERT_EQUAL_UINT64(kStep16At120 + 250000, ons[2].t);
}

void test_gate_percent() {
  Rig r;
  r.e.lane(0).gate = 10;
  r.e.start(0);
  r.on(60);
  r.runTo(20000);
  expectOff(r.offs()[0], 12500, 60);
}

void test_gate_fixed_ignores_rate() {
  Rig r;
  r.e.lane(0).gateMode = GateMode::Fixed;
  r.e.lane(0).gateMs = 30;
  r.e.lane(0).rate = Rate::Quarter;
  r.e.start(0);
  r.on(60);
  r.runTo(40000);
  expectOff(r.offs()[0], 30000, 60);
}

void test_gate_legato_overlaps_next_note() {
  Rig r;
  r.e.lane(0).gateMode = GateMode::Legato;
  r.e.start(0);
  r.on(60);
  r.on(64);
  r.runTo(kStep16At120);
  // ...on 60 | on 64, off 60
  TEST_ASSERT_EQUAL(3, r.evs.size());
  expectOn(r.evs[1], kStep16At120, 64);
  expectOff(r.evs[2], kStep16At120, 60);
  // Releasing the keys ends the last note straight away.
  r.off(60);
  r.off(64);
  r.runTo(kStep16At120 + 10);
  TEST_ASSERT_EQUAL(4, r.evs.size());
  expectOff(r.evs[3], kStep16At120, 64);
}

void test_long_gate_retriggers_and_ends_once() {
  Rig r;
  r.e.lane(0).gate = 200;
  r.e.start(0);
  r.on(60);
  r.runTo(kStep16At120);
  // on | off, on (the retrigger)
  TEST_ASSERT_EQUAL(3, r.evs.size());
  expectOn(r.evs[0], 0, 60);
  expectOff(r.evs[1], kStep16At120, 60);
  expectOn(r.evs[2], kStep16At120, 60);

  r.off(60);
  r.runTo(4 * kStep16At120);
  // Step 0's gate ends at 250 ms but step 1 still holds the note: no message.
  // The note ends once, when step 1's gate ends at 375 ms.
  TEST_ASSERT_EQUAL(4, r.evs.size());
  expectOff(r.evs[3], 3 * kStep16At120, 60);
}

void test_gate_100_ends_before_next_on() {
  Rig r;
  r.e.lane(0).gate = 100;
  r.e.start(0);
  r.on(60);
  r.on(64);
  r.runTo(kStep16At120);
  TEST_ASSERT_EQUAL(3, r.evs.size());
  expectOff(r.evs[1], kStep16At120, 60);
  expectOn(r.evs[2], kStep16At120, 64);
}

void test_free_rate_starts_on_first_note() {
  Rig r;
  r.e.lane(0).rateSync = RateSync::Free;
  r.e.lane(0).rateMs = 100;
  r.e.start(0);
  r.runTo(30000);
  r.on(60);
  r.on(64);
  r.runTo(230000);
  auto ons = r.ons();
  TEST_ASSERT_EQUAL(3, ons.size());
  expectOn(ons[0], 30000, 60);
  expectOn(ons[1], 130000, 64);
  expectOn(ons[2], 230000, 60);
  // Gate % applies to the free step length too.
  expectOff(r.offs()[0], 80000, 60);
}

void test_free_rate_ignores_tempo() {
  Rig r;
  r.e.lane(0).rateSync = RateSync::Free;
  r.e.lane(0).rateMs = 100;
  r.e.setTempo(600);
  r.e.start(0);
  r.on(60);
  r.runTo(100000);
  TEST_ASSERT_EQUAL(2, r.ons().size());
}

void test_new_chord_restarts_pattern() {
  Rig r;
  r.e.start(0);
  r.on(60);
  r.on(64);
  r.on(67);
  r.runTo(kStep16At120 + 10);  // 60, 64
  r.off(60);
  r.off(64);
  r.off(67);
  r.runTo(3 * kStep16At120 - 10);
  r.on(62);
  r.on(65);
  r.runTo(4 * kStep16At120);
  auto ons = r.ons();
  TEST_ASSERT_EQUAL(4, ons.size());
  expectOn(ons[2], 3 * kStep16At120, 62);
  expectOn(ons[3], 4 * kStep16At120, 65);
}

void test_adding_a_note_keeps_position() {
  Rig r;
  r.e.start(0);
  r.on(60);
  r.on(64);
  r.runTo(kStep16At120 + 10);  // 60, 64
  r.on(67);
  r.runTo(2 * kStep16At120);
  expectOn(r.ons()[2], 2 * kStep16At120, 67);
}

std::vector<uint8_t> randomRun(uint32_t seed) {
  Rig r;
  r.e.lane(0).mode = ArpMode::Random;
  r.e.lane(0).seed = seed;
  r.e.start(0);
  for (uint8_t n : {60, 62, 64, 65, 67, 69, 71}) r.on(n);
  r.runTo(31 * kStep16At120, 1000);
  std::vector<uint8_t> notes;
  for (const Ev& ev : r.ons()) notes.push_back(ev.m.data1);
  return notes;
}

void test_random_is_repeatable_per_seed() {
  auto a = randomRun(7), b = randomRun(7), c = randomRun(8);
  TEST_ASSERT_EQUAL(32, a.size());
  TEST_ASSERT_EQUAL_UINT8_ARRAY(a.data(), b.data(), a.size());
  TEST_ASSERT_TRUE(a != c);
  for (uint8_t n : a) TEST_ASSERT_TRUE(n >= 60 && n <= 71);
  bool varied = false;
  for (uint8_t n : a) varied |= n != a[0];
  TEST_ASSERT_TRUE(varied);
}

void test_lane_channel_and_octave() {
  Rig r;
  r.e.lane(0).channel = 3;
  r.e.lane(0).octave = 1;
  r.e.start(0);
  r.on(60);
  r.runTo(kStep16At120 / 2);
  expectOn(r.evs[0], 0, 72, 3);
  expectOff(r.evs[1], kStep16At120 / 2, 72, 3);
}

void test_channel_change_mid_note_ends_on_old_channel() {
  Rig r;
  r.e.start(0);
  r.on(60);
  r.runTo(10);
  r.e.lane(0).channel = 5;
  r.runTo(kStep16At120 / 2);
  expectOff(r.offs()[0], kStep16At120 / 2, 60, 0);
}

void test_stopped_transport_is_silent() {
  Rig r;
  r.on(60);
  r.runTo(kStep16At120 * 4);
  TEST_ASSERT_EQUAL(0, r.evs.size());
}

void test_stop_ends_sounding_notes() {
  Rig r;
  r.e.start(0);
  r.on(60);
  r.runTo(1000);
  r.e.stop();
  r.runTo(2000);
  TEST_ASSERT_EQUAL(2, r.evs.size());
  expectOff(r.evs[1], 1000, 60);
  r.runTo(kStep16At120 * 2);
  TEST_ASSERT_EQUAL(2, r.evs.size());
}

void test_restart_begins_on_the_downbeat() {
  Rig r;
  r.e.start(0);
  r.on(60);
  r.on(64);
  r.runTo(kStep16At120 + 10);
  r.e.stop();
  r.runTo(200000);
  r.e.start(200000);
  r.runTo(200000);
  auto ons = r.ons();
  expectOn(ons.back(), 200000, 60);
}

void test_non_note_messages_pass_through() {
  Rig r;
  const MidiMsg cc = MidiMsg::make(midi::kControlChange, 2, 1, 64);
  const MidiMsg sustain = MidiMsg::make(midi::kControlChange, 0, 64, 127);
  const MidiMsg bend = MidiMsg::make(midi::kPitchBend, 0, 0, 0x40);
  const MidiMsg pc = MidiMsg::make(midi::kProgramChange, 9, 5);
  r.in(cc);
  r.in(sustain);
  r.in(bend);
  r.in(pc);
  r.runTo(0);
  TEST_ASSERT_EQUAL(4, r.evs.size());
  TEST_ASSERT_TRUE(r.evs[0].m == cc);
  TEST_ASSERT_TRUE(r.evs[1].m == sustain);
  TEST_ASSERT_TRUE(r.evs[2].m == bend);
  TEST_ASSERT_TRUE(r.evs[3].m == pc);
}

void test_notes_pass_through_when_no_lane_listens() {
  Rig r;
  r.e.lane(0).source = NoteSource::Off;
  r.e.start(0);
  r.on(60, 90, 4);
  r.runTo(kStep16At120);
  r.off(60, 4);
  r.runTo(kStep16At120 + 10);
  TEST_ASSERT_EQUAL(2, r.evs.size());
  expectOn(r.evs[0], 0, 60, 4);
  expectOff(r.evs[1], kStep16At120, 60, 4);
}

void test_input_channel_filter() {
  Rig r;
  r.e.inputChannel = 1;
  r.e.start(0);
  r.on(60, 100, 0);  // not the input channel: passes through as-is
  r.on(64, 100, 1);  // arpeggiated on the lane's channel (0)
  r.runTo(kStep16At120 / 4);
  TEST_ASSERT_EQUAL(2, r.evs.size());
  expectOn(r.evs[0], 0, 60, 0);
  expectOn(r.evs[1], 0, 64, 0);
  TEST_ASSERT_EQUAL(1, r.e.laneState(0).heldCount());
}

void test_note_on_velocity_zero_is_note_off() {
  Rig r;
  r.e.start(0);
  r.on(60);
  r.in(MidiMsg::noteOn(0, 60, 0));
  TEST_ASSERT_EQUAL(0, r.e.laneState(0).heldCount());
}

void test_panic() {
  Rig r;
  r.e.lane(0).gate = 200;
  r.e.start(0);
  r.on(60);
  r.runTo(kStep16At120);  // two holders on note 60
  r.evs.clear();
  r.e.panic();
  r.runTo(kStep16At120 + 10);
  TEST_ASSERT_EQUAL(17, r.evs.size());  // one note-off, then CC 123 on 16 channels
  expectOff(r.evs[0], kStep16At120, 60);
  for (size_t i = 1; i < 17; ++i) {
    TEST_ASSERT_EQUAL_HEX8(midi::kControlChange | (i - 1), r.evs[i].m.status);
    TEST_ASSERT_EQUAL_UINT8(midi::kCcAllNotesOff, r.evs[i].m.data1);
  }
  TEST_ASSERT_EQUAL(0, r.e.laneState(0).heldCount());
  r.runTo(kStep16At120 * 4);
  TEST_ASSERT_EQUAL(17, r.evs.size());
}

// --- NoteTracker on its own -----------------------------------------------

struct Capture : MidiSink {
  std::vector<MidiMsg> msgs;
  void send(const MidiMsg& m) override { msgs.push_back(m); }
};

void test_tracker_shared_note() {
  Capture c;
  NoteTracker t(c);
  t.noteOn(0, 60, 100);  // lane A
  t.noteOn(0, 60, 90);   // Thru zone on the same channel: retrigger
  t.noteOff(0, 60);      // lane A lets go: still held by Thru
  TEST_ASSERT_EQUAL(3, c.msgs.size());
  TEST_ASSERT_TRUE(c.msgs[1] == MidiMsg::noteOff(0, 60));
  TEST_ASSERT_TRUE(c.msgs[2] == MidiMsg::noteOn(0, 60, 90));
  t.noteOff(0, 60);
  TEST_ASSERT_EQUAL(4, c.msgs.size());
  TEST_ASSERT_TRUE(c.msgs[3] == MidiMsg::noteOff(0, 60));
  t.noteOff(0, 60);  // stray off: ignored
  TEST_ASSERT_EQUAL(4, c.msgs.size());
}

void test_tracker_channels_are_separate() {
  Capture c;
  NoteTracker t(c);
  t.noteOn(0, 60, 100);
  t.noteOn(1, 60, 100);
  TEST_ASSERT_EQUAL(2, c.msgs.size());
  TEST_ASSERT_EQUAL(1, t.holders(0, 60));
  TEST_ASSERT_EQUAL(1, t.holders(1, 60));
}

// --- TempoClock -------------------------------------------------------------

void test_clock_has_no_drift() {
  TempoClock c;
  c.setTempo(1337);  // 133.7 BPM
  c.start(1000);
  uint32_t tick = 0;
  uint64_t t = 0;
  const uint32_t n = 96 * 1337 / 10 * 60;  // about an hour of ticks
  for (uint32_t i = 0; i <= n; ++i) TEST_ASSERT_TRUE(c.poll(UINT64_MAX, tick, t));
  TEST_ASSERT_EQUAL_UINT32(n, tick);
  TEST_ASSERT_EQUAL_UINT64(1000 + uint64_t(n) * 600000000ULL / (1337ULL * 96), t);
}

// --- UI link: commands and snapshots ----------------------------------------

void test_commands_edit_lane_and_transport() {
  Rig r;
  LaneParams lp = r.e.lane(0);
  lp.mode = ArpMode::Down;
  lp.channel = 2;
  r.e.apply(EngineCommand::setLane(0, lp), 0);
  r.e.apply(EngineCommand::setTempo(600), 0);
  r.e.apply(EngineCommand::simple(EngineCommand::Type::Start), 0);
  r.on(60);
  r.on(64);
  r.runTo(250000);
  auto ons = r.ons();
  TEST_ASSERT_EQUAL(2, ons.size());
  expectOn(ons[0], 0, 64, 2);
  expectOn(ons[1], 250000, 60, 2);  // 60 BPM
  r.e.apply(EngineCommand::simple(EngineCommand::Type::Stop), r.now);
  TEST_ASSERT_FALSE(r.e.playing());
}

void test_command_values_are_clamped() {
  Engine e;
  LaneParams lp;
  lp.range = 9;
  lp.gate = 250;
  e.apply(EngineCommand::setLane(0, lp), 0);
  TEST_ASSERT_EQUAL_UINT8(4, e.lane(0).range);
  TEST_ASSERT_EQUAL_UINT8(200, e.lane(0).gate);
  e.apply(EngineCommand::setLane(7, lp), 0);  // no such lane: ignored
}

void test_source_off_command_forgets_held_notes() {
  Rig r;
  r.e.start(0);
  r.on(60);
  LaneParams lp = r.e.lane(0);
  lp.source = NoteSource::Off;
  r.e.apply(EngineCommand::setLane(0, lp), 0);
  TEST_ASSERT_EQUAL(0, r.e.laneState(0).heldCount());
}

void test_snapshot() {
  Rig r;
  r.e.start(0);
  r.on(64, 90);
  r.on(60, 80);
  r.runTo(kStep16At120 + 10);
  EngineSnapshot s;
  r.e.snapshot(s);
  TEST_ASSERT_TRUE(s.playing);
  TEST_ASSERT_EQUAL_UINT16(1200, s.tempo);
  TEST_ASSERT_EQUAL_UINT32(24, s.tick);
  TEST_ASSERT_EQUAL_UINT8(2, s.lanes[0].heldCount);
  TEST_ASSERT_EQUAL_UINT8(64, s.lanes[0].held[0].note);  // played order
  TEST_ASSERT_EQUAL_UINT8(80, s.lanes[0].held[1].vel);
  TEST_ASSERT_EQUAL_UINT32(2, s.lanes[0].position);
  TEST_ASSERT_FALSE(s.lanes[0].restartPending);
  TEST_ASSERT_EQUAL_INT16(64, s.lanes[0].lastNote);
  TEST_ASSERT_EQUAL_UINT8(1, s.lanes[0].sounding);
  TEST_ASSERT_EQUAL_UINT8(0, s.lanes[1].heldCount);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_sixteenths_at_120);
  RUN_TEST(test_velocity_follows_played_note);
  RUN_TEST(test_late_note_waits_for_the_grid);
  RUN_TEST(test_rates);
  RUN_TEST(test_tempo);
  RUN_TEST(test_tempo_change_mid_bar_does_not_jump);
  RUN_TEST(test_gate_percent);
  RUN_TEST(test_gate_fixed_ignores_rate);
  RUN_TEST(test_gate_legato_overlaps_next_note);
  RUN_TEST(test_long_gate_retriggers_and_ends_once);
  RUN_TEST(test_gate_100_ends_before_next_on);
  RUN_TEST(test_free_rate_starts_on_first_note);
  RUN_TEST(test_free_rate_ignores_tempo);
  RUN_TEST(test_new_chord_restarts_pattern);
  RUN_TEST(test_adding_a_note_keeps_position);
  RUN_TEST(test_random_is_repeatable_per_seed);
  RUN_TEST(test_lane_channel_and_octave);
  RUN_TEST(test_channel_change_mid_note_ends_on_old_channel);
  RUN_TEST(test_stopped_transport_is_silent);
  RUN_TEST(test_stop_ends_sounding_notes);
  RUN_TEST(test_restart_begins_on_the_downbeat);
  RUN_TEST(test_non_note_messages_pass_through);
  RUN_TEST(test_notes_pass_through_when_no_lane_listens);
  RUN_TEST(test_input_channel_filter);
  RUN_TEST(test_note_on_velocity_zero_is_note_off);
  RUN_TEST(test_panic);
  RUN_TEST(test_tracker_shared_note);
  RUN_TEST(test_tracker_channels_are_separate);
  RUN_TEST(test_clock_has_no_drift);
  RUN_TEST(test_commands_edit_lane_and_transport);
  RUN_TEST(test_command_values_are_clamped);
  RUN_TEST(test_source_off_command_forgets_held_notes);
  RUN_TEST(test_snapshot);
  return UNITY_END();
}
