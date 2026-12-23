#pragma once
// A WebView showing the firmware's 320x240 screen beside the 12 keys and the
// encoder. The page (Source/ui/index.html) is served from BinaryData; it fetches
// each new frame as raw RGB565 from /frame.bin and sends key events back.

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "PluginProcessor.h"

class CarmiEditor : public juce::AudioProcessorEditor, private juce::Timer {
 public:
  explicit CarmiEditor(CarmiProcessor&);
  ~CarmiEditor() override;

  void resized() override;

 private:
  void timerCallback() override;
  std::optional<juce::WebBrowserComponent::Resource> serve(const juce::String& path);
  void onInput(const juce::var& event);

  CarmiProcessor& proc_;
  juce::WebBrowserComponent web_;
  uint32_t sentFrame_ = 0;
  bool sentShift_ = false, sentPlaying_ = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CarmiEditor)
};
