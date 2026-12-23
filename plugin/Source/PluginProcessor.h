#pragma once
// CARMI as a MIDI effect. The threads mirror the Pico's two cores:
//   audio thread (core 0):   host MIDI in -> carmi::Engine -> host MIDI out
//   message thread (core 1): keys from the WebView -> ui::App -> framebuffer
// joined by the same SPSC queues (EngineCommand one way, EngineSnapshot back).

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

#include "engine/engine.h"
#include "softgfx/fb_canvas.h"
#include "ui/ui.h"

class CarmiProcessor : public juce::AudioProcessor, private juce::Timer {
 public:
  CarmiProcessor();
  ~CarmiProcessor() override;

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout&) const override { return true; }
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  using AudioProcessor::processBlock;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }

  const juce::String getName() const override { return "CARMI"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return true; }
  bool isMidiEffect() const override { return true; }
  double getTailLengthSeconds() const override { return 0.0; }

  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}

  void getStateInformation(juce::MemoryBlock& destData) override;
  void setStateInformation(const void* data, int sizeInBytes) override;

  // --- for the editor (message thread) ---
  void handleInput(const carmi::ui::InputEvent& e);
  void setEditorOpen(bool open);
  // The latest frame, RGB565 little-endian, 320x240. Safe from any thread.
  std::vector<std::byte> copyFrame() const;
  uint32_t frameNumber() const { return frameNumber_.load(); }
  bool shiftOn() const { return app_->shift(); }
  bool playing() const { return snapshot_.playing; }

 private:
  void timerCallback() override;
  void pumpUi();
  static uint64_t uiNowUs();
  uint64_t audioUs(int64_t sample) const;
  void rememberLanes();

  // Audio thread only (after construction).
  carmi::Engine engine_;
  double sampleRate_ = 44100.0;
  uint64_t baseUs_ = 0;    // engine time at samplePos_ 0
  int64_t samplePos_ = 0;  // samples since the last prepareToPlay
  bool hostWasPlaying_ = false;
  uint16_t hostTempo_ = 0;
  int64_t nextSnapshotAt_ = 0;

  // Message thread only.
  std::unique_ptr<carmi::ui::App> app_;
  carmi::EngineSnapshot snapshot_;
  bool editorOpen_ = false;
  bool forceDraw_ = false;
  std::unique_ptr<carmi::softgfx::FbCanvas> canvas_;

  // Between the two.
  carmi::RingBuffer<carmi::EngineCommand, 64> toEngine_;
  carmi::RingBuffer<carmi::EngineSnapshot, 8> toUi_;

  mutable std::mutex frameMutex_;
  std::vector<std::byte> frame_;
  std::atomic<uint32_t> frameNumber_{0};

  // What gets saved with the host's project (lanes as the UI last sent them).
  mutable std::mutex stateMutex_;
  carmi::LaneParams savedLanes_[2];

  JUCE_DECLARE_WEAK_REFERENCEABLE(CarmiProcessor)
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CarmiProcessor)
};
