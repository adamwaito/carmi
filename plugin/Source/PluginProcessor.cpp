#include "PluginProcessor.h"

#include "PluginEditor.h"

using namespace carmi;

namespace {

// The engine is updated every kStep samples (0.36 ms at 44.1 kHz), and its
// output is stamped at that position in the block.
constexpr int kStep = 16;

bool fromJuce(const juce::MidiMessage& in, MidiMsg& out) {
  const auto* raw = in.getRawData();
  const int size = in.getRawDataSize();
  if (size < 1 || raw[0] < 0x80 || raw[0] >= 0xF0) return false;  // SysEx and realtime: dropped, as on the device
  out.status = raw[0];
  out.data1 = size > 1 ? raw[1] : 0;
  out.data2 = size > 2 ? raw[2] : 0;
  return true;
}

juce::MidiMessage toJuce(const MidiMsg& m) {
  const uint8_t type = m.type();
  if (type == 0xC0 || type == 0xD0) return juce::MidiMessage(m.status, m.data1);  // program change, channel pressure
  return juce::MidiMessage(m.status, m.data1, m.data2);
}

// --- saved state --------------------------------------------------------------------

constexpr int kStateVersion = 1;

juce::XmlElement* laneToXml(const LaneParams& p, int index) {
  auto* x = new juce::XmlElement("Lane");
  x->setAttribute("index", index);
  x->setAttribute("mode", int(p.mode));
  x->setAttribute("rate", int(p.rate));
  x->setAttribute("rateSync", int(p.rateSync));
  x->setAttribute("rateMs", int(p.rateMs));
  x->setAttribute("range", int(p.range));
  x->setAttribute("rangeDir", int(p.rangeDir));
  x->setAttribute("gate", int(p.gate));
  x->setAttribute("gateMode", int(p.gateMode));
  x->setAttribute("gateMs", int(p.gateMs));
  x->setAttribute("distance", int(p.distance));
  x->setAttribute("distMode", int(p.distMode));
  x->setAttribute("octave", int(p.octave));
  x->setAttribute("seed", juce::String(p.seed));
  x->setAttribute("channel", int(p.channel));
  x->setAttribute("source", int(p.source));
  return x;
}

LaneParams laneFromXml(const juce::XmlElement& x, const LaneParams& d) {
  LaneParams p;
  p.mode = ArpMode(x.getIntAttribute("mode", int(d.mode)));
  p.rate = Rate(x.getIntAttribute("rate", int(d.rate)));
  p.rateSync = RateSync(x.getIntAttribute("rateSync", int(d.rateSync)));
  p.rateMs = uint16_t(x.getIntAttribute("rateMs", d.rateMs));
  p.range = uint8_t(x.getIntAttribute("range", d.range));
  p.rangeDir = RangeDir(x.getIntAttribute("rangeDir", int(d.rangeDir)));
  p.gate = uint8_t(x.getIntAttribute("gate", d.gate));
  p.gateMode = GateMode(x.getIntAttribute("gateMode", int(d.gateMode)));
  p.gateMs = uint16_t(x.getIntAttribute("gateMs", d.gateMs));
  p.distance = int8_t(x.getIntAttribute("distance", d.distance));
  p.distMode = DistMode(x.getIntAttribute("distMode", int(d.distMode)));
  p.octave = int8_t(x.getIntAttribute("octave", d.octave));
  p.seed = uint32_t(x.getStringAttribute("seed", juce::String(d.seed)).getLargeIntValue());
  p.channel = uint8_t(x.getIntAttribute("channel", d.channel));
  p.source = NoteSource(x.getIntAttribute("source", int(d.source)));
  p.clamp();
  return p;
}

}  // namespace

CarmiProcessor::CarmiProcessor()
    : AudioProcessor(BusesProperties()),  // a MIDI effect: no audio buses
      canvas_(std::make_unique<softgfx::FbCanvas>()) {
  ui::AppInit init;
  for (int i = 0; i < 2; ++i) init.lanes[i] = savedLanes_[i] = engine_.lane(size_t(i));
  init.tempo = engine_.tempo();
  init.keyScale = engine_.keyScale;
  app_ = std::make_unique<ui::App>(init);

  engine_.start(0);  // like the device, the internal clock runs from power-up
  startTimerHz(60);
}

CarmiProcessor::~CarmiProcessor() { stopTimer(); }

juce::AudioProcessorEditor* CarmiProcessor::createEditor() { return new CarmiEditor(*this); }

// --- audio thread --------------------------------------------------------------------

void CarmiProcessor::prepareToPlay(double sampleRate, int) {
  // Engine time must never go backwards: carry the elapsed time over a rate change.
  baseUs_ = audioUs(samplePos_);
  samplePos_ = 0;
  nextSnapshotAt_ = 0;
  sampleRate_ = sampleRate > 0 ? sampleRate : 44100.0;
}

uint64_t CarmiProcessor::audioUs(int64_t sample) const {
  return baseUs_ + uint64_t(double(sample) * 1.0e6 / sampleRate_);
}

void CarmiProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals noDenormals;
  buffer.clear();
  const int n = buffer.getNumSamples();

  // Follow the host's tempo, and restart the pattern when its transport starts.
  if (auto* ph = getPlayHead()) {
    if (auto pos = ph->getPosition()) {
      if (auto bpm = pos->getBpm()) {
        const auto t = uint16_t(juce::jlimit(1.0, 999.0, *bpm) * 10.0 + 0.5);
        if (t != hostTempo_) {
          hostTempo_ = t;
          engine_.setTempo(t);
        }
      }
      const bool playing = pos->getIsPlaying();
      if (playing && !hostWasPlaying_) {
        engine_.stop();
        engine_.start(audioUs(samplePos_));
      }
      hostWasPlaying_ = playing;
    }
  }

  EngineCommand cmd;
  while (toEngine_.pop(cmd)) engine_.apply(cmd, audioUs(samplePos_));

  juce::MidiBuffer out;
  int cur = 0;
  auto drain = [&](int at) {
    MidiMsg m;
    while (engine_.popOutput(m)) out.addEvent(toJuce(m), at);
  };
  auto runTo = [&](int end) {
    while (cur < end) {
      engine_.update(audioUs(samplePos_ + cur));
      drain(cur);
      cur = std::min(cur + kStep, end);
    }
  };

  for (const auto meta : midi) {
    const int at = juce::jlimit(0, std::max(0, n - 1), meta.samplePosition);
    runTo(at);
    MidiMsg m;
    if (!fromJuce(meta.getMessage(), m)) continue;
    const uint64_t t = audioUs(samplePos_ + at);
    engine_.midiIn(m, t);
    engine_.update(t);  // a FREE lane starts on the note itself
    drain(at);
  }
  runTo(n);
  midi.swapWith(out);

  samplePos_ += n;
  if (samplePos_ >= nextSnapshotAt_) {
    EngineSnapshot s;
    engine_.snapshot(s);
    toUi_.push(s);  // dropped if the UI is behind; the next one will do
    nextSnapshotAt_ = samplePos_ + int64_t(sampleRate_ * 0.005);
  }
}

// --- message thread ------------------------------------------------------------------

uint64_t CarmiProcessor::uiNowUs() {
  return uint64_t(juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks()) * 1.0e6);
}

void CarmiProcessor::timerCallback() { pumpUi(); }

void CarmiProcessor::handleInput(const ui::InputEvent& e) {
  app_->handle(e, uiNowUs());
  pumpUi();
}

void CarmiProcessor::setEditorOpen(bool open) {
  editorOpen_ = open;
  forceDraw_ = open;
  if (open) pumpUi();
}

void CarmiProcessor::pumpUi() {
  const uint64_t now = uiNowUs();
  EngineSnapshot s;
  bool got = false;
  while (toUi_.pop(s)) got = true;
  if (got) {
    snapshot_ = s;
    app_->setSnapshot(s);
  }
  app_->update(now);

  EngineCommand c;
  bool sent = false;
  while (app_->popCommand(c)) {
    toEngine_.push(c);
    sent = true;
  }
  if (sent) rememberLanes();

  if (!editorOpen_ || !(forceDraw_ || app_->needsRedraw(now))) return;
  forceDraw_ = false;
  app_->draw(*canvas_, now);
  {
    std::lock_guard<std::mutex> lock(frameMutex_);
    const auto* px = canvas_->pixels();
    frame_.resize(size_t(softgfx::FbCanvas::kWidth * softgfx::FbCanvas::kHeight) * 2);
    for (size_t i = 0; i < frame_.size() / 2; ++i) {  // little-endian, whatever the host
      frame_[2 * i] = std::byte(px[i] & 0xFF);
      frame_[2 * i + 1] = std::byte(px[i] >> 8);
    }
  }
  ++frameNumber_;
}

std::vector<std::byte> CarmiProcessor::copyFrame() const {
  std::lock_guard<std::mutex> lock(frameMutex_);
  return frame_;
}

void CarmiProcessor::rememberLanes() {
  std::lock_guard<std::mutex> lock(stateMutex_);
  for (int i = 0; i < 2; ++i) savedLanes_[i] = app_->laneParams(i);
}

// --- saved state ---------------------------------------------------------------------

void CarmiProcessor::getStateInformation(juce::MemoryBlock& destData) {
  juce::XmlElement xml("CARMI");
  xml.setAttribute("version", kStateVersion);
  {
    std::lock_guard<std::mutex> lock(stateMutex_);
    for (int i = 0; i < 2; ++i) xml.addChildElement(laneToXml(savedLanes_[i], i));
  }
  copyXmlToBinary(xml, destData);
}

void CarmiProcessor::setStateInformation(const void* data, int sizeInBytes) {
  const auto xml = getXmlFromBinary(data, sizeInBytes);
  if (!xml || !xml->hasTagName("CARMI") || xml->getIntAttribute("version") > kStateVersion) return;

  LaneParams lanes[2];
  {
    std::lock_guard<std::mutex> lock(stateMutex_);
    lanes[0] = savedLanes_[0];
    lanes[1] = savedLanes_[1];
  }
  for (auto* x : xml->getChildWithTagNameIterator("Lane")) {
    const int i = x->getIntAttribute("index", -1);
    if (i == 0 || i == 1) lanes[i] = laneFromXml(*x, lanes[i]);
  }

  // The UI and the engine queue belong to the message thread.
  auto apply = [this, a = lanes[0], b = lanes[1]] {
    ui::AppInit init;
    init.lanes[0] = a;
    init.lanes[1] = b;
    init.tempo = snapshot_.tempo;
    app_ = std::make_unique<ui::App>(init);
    app_->setSnapshot(snapshot_);
    toEngine_.push(EngineCommand::setLane(0, a));
    toEngine_.push(EngineCommand::setLane(1, b));
    rememberLanes();
    forceDraw_ = true;
  };
  if (juce::MessageManager::getInstance()->isThisTheMessageThread())
    apply();
  else
    juce::MessageManager::callAsync([safe = juce::WeakReference<CarmiProcessor>(this), apply] {
      if (safe) apply();
    });
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CarmiProcessor(); }
