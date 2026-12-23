#include "engine/engine.h"

namespace carmi {

Engine::Engine() {
  // Lane A plays what comes in; lane B stays silent until lanes can be linked
  // and unlinked (build step 4).
  lanes_[0].params.source = NoteSource::Input;
  lanes_[0].params.channel = 0;
  lanes_[1].params.source = NoteSource::Off;
  lanes_[1].params.channel = 1;
}

void Engine::midiIn(const MidiMsg& m, uint64_t /*nowUs*/) {
  const uint8_t type = m.type();
  if (type == midi::kNoteOn || type == midi::kNoteOff) {
    const bool on = type == midi::kNoteOn && m.data2 > 0;
    const bool listening = inputChannel == kOmni || m.channel() == uint8_t(inputChannel);

    bool routed = false;
    if (listening) {
      for (ArpLane& lane : lanes_) {
        if (lane.params.source != NoteSource::Input) continue;
        routed = true;
        if (on)
          lane.noteOn(m.data1, m.data2);
        else
          lane.noteOff(m.data1, tracker_);
      }
    }
    if (!routed) {
      // Nothing is arpeggiating these notes: pass them through, still tracked so
      // they can share a channel with a lane.
      if (on)
        tracker_.noteOn(m.channel(), m.data1, m.data2);
      else
        tracker_.noteOff(m.channel(), m.data1);
    }
    return;
  }

  // Every other channel message (CC, pitch bend, program change, pressure,
  // sustain) passes straight through.
  if (m.status >= 0x80 && m.status < 0xF0) send(m);
}

void Engine::update(uint64_t nowUs) {
  for (ArpLane& lane : lanes_) lane.params.clamp();

  uint32_t tick;
  uint64_t tickUs;
  while (clock_.poll(nowUs, tick, tickUs)) {
    for (ArpLane& lane : lanes_) lane.onTick(tick, tickUs, clock_, keyScale, tracker_);
  }
  for (ArpLane& lane : lanes_) lane.update(nowUs, clock_.running(), keyScale, tracker_);
}

void Engine::start(uint64_t nowUs) {
  if (clock_.running()) return;
  for (ArpLane& lane : lanes_) lane.transportStart();
  clock_.start(nowUs);
}

void Engine::stop() {
  if (!clock_.running()) return;
  clock_.stop();
  for (ArpLane& lane : lanes_) lane.transportStop(tracker_);
}

void Engine::apply(const EngineCommand& c, uint64_t nowUs) {
  switch (c.type) {
    case EngineCommand::Type::SetLane:
      if (c.lane < kLaneCount) {
        ArpLane& lane = lanes_[c.lane];
        const NoteSource was = lane.params.source;
        lane.params = c.params;
        lane.params.clamp();
        // A lane that stops listening to input forgets what was held.
        if (was == NoteSource::Input && lane.params.source != NoteSource::Input) lane.clearHeld(tracker_);
      }
      break;
    case EngineCommand::Type::SetTempo:
      setTempo(c.tempo);
      break;
    case EngineCommand::Type::SetKeyScale:
      keyScale = c.keyScale;
      break;
    case EngineCommand::Type::SetInputChannel:
      inputChannel = c.inputChannel < 0 ? kOmni : int8_t(c.inputChannel & 0x0F);
      break;
    case EngineCommand::Type::Start:
      start(nowUs);
      break;
    case EngineCommand::Type::Stop:
      stop();
      break;
    case EngineCommand::Type::Panic:
      panic();
      break;
  }
}

void Engine::snapshot(EngineSnapshot& s) const {
  s.playing = clock_.running();
  s.tempo = clock_.tempo();
  s.tick = clock_.currentTick();
  for (size_t i = 0; i < kLaneCount && i < 2; ++i) {
    const ArpLane& lane = lanes_[i];
    LaneSnapshot& ls = s.lanes[i];
    ls.heldCount = uint8_t(lane.heldCount());
    for (size_t k = 0; k < lane.heldCount(); ++k) ls.held[k] = lane.held()[k];
    ls.position = lane.position();
    ls.restartPending = lane.restartPending();
    ls.lastNote = lane.lastNote();
    ls.sounding = uint8_t(lane.soundingCount());
  }
}

void Engine::panic() {
  for (ArpLane& lane : lanes_) {
    lane.releaseAll(tracker_);
    lane.clearHeld(tracker_);
  }
  tracker_.allOff();
  for (uint8_t ch = 0; ch < 16; ++ch) send(MidiMsg::make(midi::kControlChange, ch, midi::kCcAllNotesOff, 0));
}

}  // namespace carmi
