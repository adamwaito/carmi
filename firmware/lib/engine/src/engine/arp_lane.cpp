#include "engine/arp_lane.h"

namespace carmi {

void ArpLane::noteOn(uint8_t note, uint8_t vel) {
  for (size_t i = 0; i < heldCount_; ++i) {
    if (held_[i].note == note) {
      held_[i].vel = vel;
      return;
    }
  }
  if (heldCount_ >= kMaxHeld) return;
  if (heldCount_ == 0) {
    // First note after silence: start the pattern from the top.
    restart_ = true;
    freeArmed_ = false;
  }
  held_[heldCount_++] = NoteVel{note, vel};
}

void ArpLane::noteOff(uint8_t note, NoteTracker& out) {
  for (size_t i = 0; i < heldCount_; ++i) {
    if (held_[i].note == note) {
      for (size_t j = i + 1; j < heldCount_; ++j) held_[j - 1] = held_[j];
      --heldCount_;
      break;
    }
  }
  if (heldCount_ == 0) releaseLegato(out);
}

void ArpLane::clearHeld(NoteTracker& out) {
  heldCount_ = 0;
  releaseLegato(out);
}

void ArpLane::transportStart() {
  restart_ = true;
  freeArmed_ = false;
}

void ArpLane::transportStop(NoteTracker& out) {
  releaseAll(out);
  lastNote_ = -1;
  restart_ = true;
  freeArmed_ = false;
}

void ArpLane::onTick(uint32_t tick, uint64_t tickUs, const TempoClock& clock, KeyScale ks, NoteTracker& out) {
  if (params.rateSync != RateSync::Sync) return;
  const uint32_t tps = ticksPerStep(params.rate);
  if (tick % tps != 0) return;
  releaseDue(tickUs, out);
  if (!active()) return;
  fireStep(tickUs, clock.ticksToUs(tps), ks, out);
}

void ArpLane::update(uint64_t nowUs, bool running, KeyScale ks, NoteTracker& out) {
  if (running && params.rateSync == RateSync::Free && active()) {
    const uint64_t stepUs = uint64_t(params.rateMs) * 1000;
    if (!freeArmed_) {
      nextFreeUs_ = nowUs;  // FREE lanes start on the first note, not on a grid
      freeArmed_ = true;
    }
    if (nextFreeUs_ <= nowUs) {
      releaseDue(nextFreeUs_, out);
      fireStep(nextFreeUs_, stepUs, ks, out);
      nextFreeUs_ += stepUs;
      if (nextFreeUs_ <= nowUs) nextFreeUs_ = nowUs + stepUs;  // fell behind: don't burst
    }
  } else if (params.rateSync == RateSync::Free) {
    freeArmed_ = false;
  }
  releaseDue(nowUs, out);
}

void ArpLane::fireStep(uint64_t atUs, uint64_t stepUs, KeyScale ks, NoteTracker& out) {
  if (restart_) {
    pos_ = 0;
    rng_.reseed(params.seed);
    restart_ = false;
  }

  NoteVel seq[kMaxSequence];
  const size_t n = buildSequence(held_, heldCount_, params, ks, seq);
  if (n == 0) {
    // Everything shifted out of MIDI range: a rest.
    releaseLegato(out);
    ++pos_;
    return;
  }

  const size_t idx = params.mode == ArpMode::Random ? rng_.below(uint32_t(n)) : pos_ % n;
  ++pos_;
  const NoteVel nv = seq[idx];
  const uint8_t ch = params.channel & 0x0F;

  out.noteOn(ch, nv.note, nv.vel);
  lastNote_ = nv.note;
  // Legato: the previous note ends just after the new one starts, so they overlap.
  releaseLegato(out);

  if (pendingCount_ >= kMaxPending) {
    out.noteOff(pending_[0].ch, pending_[0].note);
    removePending(0);
  }
  Pending& p = pending_[pendingCount_++];
  p.ch = ch;
  p.note = nv.note;
  p.legato = false;
  switch (params.gateMode) {
    case GateMode::Fixed:
      p.offUs = atUs + uint64_t(params.gateMs) * 1000;
      break;
    case GateMode::Legato:
      p.legato = true;
      p.offUs = UINT64_MAX;
      break;
    case GateMode::Percent:
    default:
      p.offUs = atUs + stepUs * params.gate / 100;
      break;
  }
}

void ArpLane::releaseDue(uint64_t nowUs, NoteTracker& out) {
  size_t i = 0;
  while (i < pendingCount_) {
    if (!pending_[i].legato && pending_[i].offUs <= nowUs) {
      out.noteOff(pending_[i].ch, pending_[i].note);
      removePending(i);
    } else {
      ++i;
    }
  }
}

void ArpLane::releaseLegato(NoteTracker& out) {
  size_t i = 0;
  while (i < pendingCount_) {
    if (pending_[i].legato) {
      out.noteOff(pending_[i].ch, pending_[i].note);
      removePending(i);
    } else {
      ++i;
    }
  }
}

void ArpLane::releaseAll(NoteTracker& out) {
  for (size_t i = 0; i < pendingCount_; ++i) out.noteOff(pending_[i].ch, pending_[i].note);
  pendingCount_ = 0;
}

void ArpLane::removePending(size_t i) {
  for (size_t j = i + 1; j < pendingCount_; ++j) pending_[j - 1] = pending_[j];
  --pendingCount_;
}

}  // namespace carmi
