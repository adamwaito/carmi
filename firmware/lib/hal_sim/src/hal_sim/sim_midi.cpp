#include "hal_sim/sim_midi.h"

#include <RtMidi.h>

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace carmi::sim {

namespace {

std::string lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return char(std::tolower(c)); });
  return s;
}

void onMessage(double, std::vector<unsigned char>* msg, void* user) {
  if (msg && !msg->empty()) static_cast<SimMidi*>(user)->received(msg->data(), msg->size());
}

template <typename Port>
int findPort(Port& p, const std::string& match, const char* own) {
  const std::string want = lower(match);
  for (unsigned i = 0; i < p.getPortCount(); ++i) {
    const std::string name = p.getPortName(i);
    if (name.find(own) != std::string::npos) continue;  // never loop into ourselves
    if (lower(name).find(want) != std::string::npos) return int(i);
  }
  return -1;
}

}  // namespace

SimMidi::SimMidi() = default;
SimMidi::~SimMidi() = default;

void SimMidi::listPorts() {
  try {
    RtMidiIn in;
    RtMidiOut out;
    fprintf(stderr, "MIDI inputs:\n");
    for (unsigned i = 0; i < in.getPortCount(); ++i) fprintf(stderr, "  %s\n", in.getPortName(i).c_str());
    fprintf(stderr, "MIDI outputs:\n");
    for (unsigned i = 0; i < out.getPortCount(); ++i) fprintf(stderr, "  %s\n", out.getPortName(i).c_str());
  } catch (const RtMidiError& e) {
    fprintf(stderr, "MIDI: %s\n", e.getMessage().c_str());
  }
}

bool SimMidi::open(const std::string& inMatch, const std::string& outMatch) {
  try {
    auto vin = std::make_unique<RtMidiIn>();
    vin->openVirtualPort("CARMI In");
    vin->setCallback(onMessage, this);
    ins_.push_back(std::move(vin));

    auto vout = std::make_unique<RtMidiOut>();
    vout->openVirtualPort("CARMI Out");
    outs_.push_back(std::move(vout));

    if (!inMatch.empty()) {
      auto in = std::make_unique<RtMidiIn>();
      const int i = findPort(*in, inMatch, "CARMI");
      if (i < 0) {
        fprintf(stderr, "No MIDI input matching \"%s\".\n", inMatch.c_str());
        listPorts();
        return false;
      }
      fprintf(stderr, "MIDI in:  %s\n", in->getPortName(unsigned(i)).c_str());
      in->openPort(unsigned(i));
      in->setCallback(onMessage, this);
      ins_.push_back(std::move(in));
    }
    if (!outMatch.empty()) {
      auto out = std::make_unique<RtMidiOut>();
      const int i = findPort(*out, outMatch, "CARMI");
      if (i < 0) {
        fprintf(stderr, "No MIDI output matching \"%s\".\n", outMatch.c_str());
        listPorts();
        return false;
      }
      fprintf(stderr, "MIDI out: %s\n", out->getPortName(unsigned(i)).c_str());
      out->openPort(unsigned(i));
      outs_.push_back(std::move(out));
    }
  } catch (const RtMidiError& e) {
    fprintf(stderr, "MIDI: %s\n", e.getMessage().c_str());
    return false;
  }
  return true;
}

void SimMidi::received(const unsigned char* b, size_t n) {
  // Channel voice messages only; clock and SysEx come later.
  if (n < 2 || b[0] < 0x80 || b[0] >= 0xF0) return;
  MidiMsg m;
  m.status = b[0];
  m.data1 = b[1] & 0x7F;
  m.data2 = n > 2 ? (b[2] & 0x7F) : 0;
  in_.push(m);
}

void SimMidi::send(const MidiMsg& m) {
  const uint8_t type = m.type();
  const bool twoBytes = type == midi::kProgramChange || type == midi::kChannelPressure;
  const unsigned char bytes[3] = {m.status, m.data1, m.data2};
  for (auto& out : outs_) {
    try {
      out->sendMessage(bytes, twoBytes ? 2 : 3);
    } catch (const RtMidiError&) {
    }
  }
}

}  // namespace carmi::sim
