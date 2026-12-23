// Headless checks of CarmiProcessor as a host would drive it: blocks of 512
// samples at 48 kHz, MIDI in, a fake play head. Run: plugin/build/CARMI_Check_artefacts/Release/CARMI_Check
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>

#include <cstdio>
#include <vector>

#include "PluginProcessor.h"

namespace {

int failures = 0;
void check(bool ok, const char* what) {
  std::printf("%s  %s\n", ok ? "pass" : "FAIL", what);
  if (!ok) ++failures;
}

struct FakePlayHead : juce::AudioPlayHead {
  double bpm = 120.0;
  bool playing = false;
  juce::Optional<PositionInfo> getPosition() const override {
    PositionInfo p;
    p.setBpm(bpm);
    p.setIsPlaying(playing);
    return p;
  }
};

struct NoteOn {
  int64_t sample;
  int note;
};

constexpr double kRate = 48000.0;
constexpr int kBlock = 512;

struct Rig {
  CarmiProcessor proc;
  FakePlayHead head;
  int64_t pos = 0;
  std::vector<NoteOn> ons;
  int offs = 0;

  Rig() {
    proc.setPlayHead(&head);
    proc.prepareToPlay(kRate, kBlock);
  }

  // Run `seconds`, sending `in` (sample offset within the first block) first.
  void run(double seconds, std::vector<std::pair<int, juce::MidiMessage>> in = {}) {
    juce::AudioBuffer<float> audio(0, kBlock);
    const int64_t end = pos + int64_t(seconds * kRate);
    bool first = true;
    while (pos < end) {
      juce::MidiBuffer midi;
      if (first)
        for (auto& [at, m] : in) midi.addEvent(m, at);
      first = false;
      proc.processBlock(audio, midi);
      for (const auto meta : midi) {
        const auto m = meta.getMessage();
        if (m.isNoteOn()) ons.push_back({pos + meta.samplePosition, m.getNoteNumber()});
        else if (m.isNoteOff()) ++offs;
      }
      pos += kBlock;
    }
  }

  void tap(carmi::ui::Key k) {
    proc.handleInput(carmi::ui::InputEvent::down(k));
    proc.handleInput(carmi::ui::InputEvent::up(k));
  }
};

std::vector<std::pair<int, juce::MidiMessage>> chord(int at, bool on) {
  std::vector<std::pair<int, juce::MidiMessage>> v;
  for (int n : {60, 64, 67})
    v.push_back({at, on ? juce::MidiMessage::noteOn(1, n, uint8_t(100)) : juce::MidiMessage::noteOff(1, n)});
  return v;
}

}  // namespace

int main() {
  juce::ScopedJuceInitialiser_GUI juce;

  {
    Rig r;
    r.run(0.1);  // let the clock run a little first
    r.run(1.0, chord(100, true));
    std::printf("      %zu note-ons in 1 s at 120 BPM, 1/16:", r.ons.size());
    for (auto& o : r.ons) std::printf(" %d@%lld", o.note, (long long)o.sample);
    std::printf("\n");
    check(r.ons.size() >= 7 && r.ons.size() <= 9, "about 8 arp notes a second at 120 BPM 1/16");
    bool even = r.ons.size() >= 3;
    for (size_t i = 2; i < r.ons.size(); ++i) {
      const auto gap = r.ons[i].sample - r.ons[i - 1].sample;
      even = even && std::abs(gap - 6000) <= 16;  // 125 ms, within one update step
    }
    check(even, "steps are 125 ms (6000 samples) apart, within 16 samples");
    bool up = r.ons.size() >= 3;
    for (size_t i = 0; i + 1 < r.ons.size(); ++i) {
      const int a = r.ons[i].note, b = r.ons[i + 1].note;
      up = up && ((a == 60 && b == 64) || (a == 64 && b == 67) || (a == 67 && b == 60));
    }
    check(up, "mode UP cycles 60 64 67");

    // Edit through the firmware UI: Mode is the first ARP row; RIGHT picks the next mode.
    r.tap(carmi::ui::Key::Right);
    r.ons.clear();
    r.run(1.0);
    bool down = r.ons.size() >= 3;
    for (size_t i = 0; i + 1 < r.ons.size(); ++i) {
      const int a = r.ons[i].note, b = r.ons[i + 1].note;
      down = down && ((a == 67 && b == 64) || (a == 64 && b == 60) || (a == 60 && b == 67));
    }
    check(down, "RIGHT on the Mode row switches to DOWN (67 64 60)");

    r.run(0.2, chord(0, false));
    r.ons.clear();
    r.run(0.5);
    check(r.ons.empty(), "silent after the chord is released");

    // Host tempo: 60 BPM halves the rate.
    r.head.bpm = 60.0;
    r.run(0.05);
    r.ons.clear();
    r.run(1.0, chord(0, true));
    check(r.ons.size() >= 3 && r.ons.size() <= 5, "follows host tempo (60 BPM: about 4 a second)");
    r.run(0.1, chord(0, false));

    // State round trip into a fresh instance.
    juce::MemoryBlock state;
    r.proc.getStateInformation(state);
    Rig r2;
    r2.proc.setStateInformation(state.getData(), int(state.getSize()));
    r2.run(0.05);
    r2.run(1.0, chord(0, true));
    bool restored = r2.ons.size() >= 3 && r2.ons[0].note == 67;
    check(restored, "saved state restores mode DOWN in a new instance");
    std::printf("      state: %s\n", juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()))
                                        ->toString(juce::XmlElement::TextFormat().singleLine())
                                        .toRawUTF8());
  }

  {
    // Host transport start restarts the pattern from the top on the next step.
    Rig r;
    r.run(1.0, chord(0, true));
    r.head.playing = true;
    r.ons.clear();
    r.run(0.3);
    check(!r.ons.empty() && r.ons[0].note == 60 && r.ons[0].sample - (r.pos - int64_t(0.3 * kRate)) < 6000 + kBlock,
          "host play restarts the pattern from its first note");
  }

  {
    // A frame is drawn once the editor side asks for one.
    Rig r;
    r.proc.setEditorOpen(true);
    const auto frame = r.proc.copyFrame();
    int lit = 0;
    for (size_t i = 0; i + 1 < frame.size(); i += 2) lit += (frame[i] != std::byte{0} || frame[i + 1] != std::byte{0});
    check(frame.size() == 320 * 240 * 2 && lit > 2000, "editor open draws a 320x240 RGB565 frame");
    r.proc.setEditorOpen(false);
  }

  std::printf(failures ? "\n%d check(s) FAILED\n" : "\nall checks passed\n", failures);
  return failures ? 1 : 0;
}
