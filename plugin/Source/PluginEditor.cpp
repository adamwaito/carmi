#include "PluginEditor.h"

#include "BinaryData.h"

using carmi::ui::InputEvent;
using carmi::ui::Key;

namespace {

constexpr int kEditorW = 1040;
constexpr int kEditorH = 560;

std::vector<std::byte> bytesOf(const char* data, int size) {
  const auto* p = reinterpret_cast<const std::byte*>(data);
  return {p, p + size};
}

}  // namespace

CarmiEditor::CarmiEditor(CarmiProcessor& p)
    : AudioProcessorEditor(p),
      proc_(p),
      web_(juce::WebBrowserComponent::Options{}
               .withNativeIntegrationEnabled()
               .withKeepPageLoadedWhenBrowserIsHidden()
               .withResourceProvider([this](const juce::String& path) { return serve(path); })
               .withEventListener("input", [this](juce::var e) { onInput(e); })) {
  addAndMakeVisible(web_);
  setSize(kEditorW, kEditorH);
  web_.goToURL(juce::WebBrowserComponent::getResourceProviderRoot());
  proc_.setEditorOpen(true);
  startTimerHz(60);
}

CarmiEditor::~CarmiEditor() {
  stopTimer();
  proc_.setEditorOpen(false);
}

void CarmiEditor::resized() { web_.setBounds(getLocalBounds()); }

std::optional<juce::WebBrowserComponent::Resource> CarmiEditor::serve(const juce::String& path) {
  const auto file = path.upToFirstOccurrenceOf("?", false, false);
  if (file == "/" || file == "/index.html")
    return juce::WebBrowserComponent::Resource{bytesOf(BinaryData::index_html, BinaryData::index_htmlSize),
                                               "text/html"};
  if (file == "/frame.bin") return juce::WebBrowserComponent::Resource{proc_.copyFrame(), "application/octet-stream"};
  return std::nullopt;
}

// Tell the page about a new frame, and about the key lights (Shift latch, Play).
void CarmiEditor::timerCallback() {
  const uint32_t n = proc_.frameNumber();
  const bool shift = proc_.shiftOn(), playing = proc_.playing();
  if (n == sentFrame_ && shift == sentShift_ && playing == sentPlaying_) return;
  sentFrame_ = n;
  sentShift_ = shift;
  sentPlaying_ = playing;
  auto* o = new juce::DynamicObject();
  o->setProperty("frame", int(n));
  o->setProperty("shift", shift);
  o->setProperty("playing", playing);
  web_.emitEventIfBrowserIsVisible("frame", juce::var(o));
}

// {type: "down"|"up", key: "UP", repeat}, {type: "turn", delta}, {type: "encDown"|"encUp"}
void CarmiEditor::onInput(const juce::var& e) {
  const auto type = e["type"].toString();
  if (type == "turn") {
    const int d = juce::jlimit(-8, 8, int(e["delta"]));
    if (d) proc_.handleInput(InputEvent::turn(d));
  } else if (type == "encDown") {
    proc_.handleInput(InputEvent::encoderDown());
  } else if (type == "encUp") {
    proc_.handleInput(InputEvent::encoderUp());
  } else if (type == "down" || type == "up") {
    Key k;
    if (!carmi::ui::parseKey(e["key"].toString().toRawUTF8(), k)) return;
    proc_.handleInput(type == "down" ? InputEvent::down(k, bool(e["repeat"])) : InputEvent::up(k));
  }
}
