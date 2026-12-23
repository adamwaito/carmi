// CARMI desktop simulator: the real engine and UI in a 320x240 SDL window,
// with Mac MIDI in/out. Threads mirror the Pico's cores:
//   engine thread (core 0): MIDI in -> engine -> MIDI out
//   UI thread     (core 1): keys/encoder -> ui::App -> framebuffer -> window
// connected by the same SPSC queues the device will use.
//
//   carmi_sim [--in NAME] [--out NAME] [--scale N] [--list]
//   carmi_sim --shot out.bmp [--keys "DOWN,RIGHT,+SHIFT"] [--notes 60,64,67] [--ms 900]
//
// --shot renders one frame headless (no window, no MIDI) after pressing
// --keys and holding --notes for --ms of play.

#define LGFX_AUTODETECT
#include <LovyanGFX.hpp>
#include <LGFX_AUTODETECT.hpp>
#include <lgfx/v1/platforms/sdl/Panel_sdl.hpp>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "engine/engine.h"
#include "gfx/lgfx_canvas.h"
#include "hal_sim/sim_keys.h"
#include "hal_sim/sim_midi.h"
#include "ui/ui.h"

using namespace carmi;

namespace {

uint64_t nowUs() {
  using namespace std::chrono;
  static const auto t0 = steady_clock::now();
  return uint64_t(duration_cast<microseconds>(steady_clock::now() - t0).count());
}

struct Options {
  std::string in, out, shot, keys, notes = "";
  int scale = 3;
  int ms = 900;
  bool list = false;
  bool selftest = false;
};

Options opts;
sim::SimKeys keys;
sim::SimMidi midiPorts;
Engine engine;
RingBuffer<EngineCommand, 64> toEngine;
RingBuffer<EngineSnapshot, 8> toUi;
std::atomic<bool> engineRunning{true};

ui::AppInit initFrom(const Engine& e) {
  ui::AppInit init;
  init.lanes[0] = const_cast<Engine&>(e).lane(0);
  init.lanes[1] = const_cast<Engine&>(e).lane(1);
  init.tempo = e.tempo();
  init.keyScale = e.keyScale;
  return init;
}

// --- engine thread (core 0) --------------------------------------------------

void engineLoop() {
  uint64_t nextSnap = 0;
  while (engineRunning.load()) {
    const uint64_t now = nowUs();
    MidiMsg m;
    while (midiPorts.read(m)) engine.midiIn(m, now);
    EngineCommand c;
    while (toEngine.pop(c)) engine.apply(c, now);
    engine.update(now);
    while (engine.popOutput(m)) midiPorts.send(m);
    if (now >= nextSnap) {
      EngineSnapshot s;
      engine.snapshot(s);
      toUi.push(s);  // dropped if the UI is behind; the next one will do
      nextSnap = now + 5000;
    }
    std::this_thread::sleep_for(std::chrono::microseconds(200));
  }
  engine.panic();
  MidiMsg m;
  while (engine.popOutput(m)) midiPorts.send(m);
}

// --- UI thread (core 1) --------------------------------------------------------

int uiThread(bool* running) {
  lgfx::LGFX lcd(ui::App::kWidth, ui::App::kHeight, uint_fast8_t(opts.scale));
  lcd.init();
  lgfx::LGFX_Sprite frame(&lcd);
  frame.setColorDepth(16);
  frame.createSprite(ui::App::kWidth, ui::App::kHeight);
  gfx::LgfxCanvas canvas(frame);

  ui::App app(initFrom(engine));
  std::thread engineThread(engineLoop);

  while (*running) {
    const uint64_t now = nowUs();
    ui::InputEvent e;
    while (keys.pop(e)) app.handle(e, now);
    EngineSnapshot s;
    bool got = false;
    while (toUi.pop(s)) got = true;
    if (got) app.setSnapshot(s);
    app.update(now);
    EngineCommand c;
    while (app.popCommand(c)) toEngine.push(c);
    if (app.needsRedraw(now)) {
      app.draw(canvas, now);
      frame.pushSprite(0, 0);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(8));
  }

  engineRunning = false;
  engineThread.join();
  return 0;
}

// --- headless screenshot ---------------------------------------------------------

std::vector<std::string> split(const std::string& s, char sep) {
  std::vector<std::string> out;
  std::stringstream ss(s);
  std::string item;
  while (std::getline(ss, item, sep))
    if (!item.empty()) out.push_back(item);
  return out;
}

int screenshot() {
  ui::App app(initFrom(engine));
  uint64_t t = 0;
  auto pump = [&]() {
    EngineCommand c;
    while (app.popCommand(c)) engine.apply(c, t);
  };

  for (const std::string& tok : split(opts.keys, ',')) {
    ui::Key k;
    if (tok == "ENC+" || tok == "ENC-") {
      app.handle(ui::InputEvent::turn(tok == "ENC+" ? 1 : -1), t);
    } else if (tok == "CLICK") {
      app.handle(ui::InputEvent::encoderDown(), t);
      app.handle(ui::InputEvent::encoderUp(), t);
    } else if ((tok[0] == '+' || tok[0] == '-') && ui::parseKey(tok.c_str() + 1, k)) {
      app.handle(tok[0] == '+' ? ui::InputEvent::down(k) : ui::InputEvent::up(k), t);
    } else if (ui::parseKey(tok.c_str(), k)) {
      app.handle(ui::InputEvent::down(k), t);
      app.handle(ui::InputEvent::up(k), t);
    } else {
      fprintf(stderr, "unknown key: %s\n", tok.c_str());
      return 2;
    }
    pump();
  }

  const auto notes = split(opts.notes, ',');
  if (!notes.empty()) {
    engine.start(t);
    for (const std::string& n : notes) engine.midiIn(MidiMsg::noteOn(0, uint8_t(atoi(n.c_str())), 100), t);
    for (; t <= uint64_t(opts.ms) * 1000; t += 1000) engine.update(t);
    MidiMsg m;
    while (engine.popOutput(m)) {
    }
  }
  EngineSnapshot s;
  engine.snapshot(s);
  app.setSnapshot(s);

  lgfx::LGFX_Sprite frame;
  frame.setColorDepth(16);
  frame.createSprite(ui::App::kWidth, ui::App::kHeight);
  gfx::LgfxCanvas canvas(frame);
  app.draw(canvas, t);

  // 24-bit BMP (convert with `sips -s format png`); LovyanGFX's PNG encoder
  // doesn't work on a parentless sprite.
  const int W = ui::App::kWidth, H = ui::App::kHeight, rowBytes = W * 3;
  FILE* f = fopen(opts.shot.c_str(), "wb");
  if (!f) {
    fprintf(stderr, "can't write %s\n", opts.shot.c_str());
    return 1;
  }
  auto le32 = [&](uint32_t v) { for (int i = 0; i < 4; ++i) fputc(int((v >> (8 * i)) & 0xFF), f); };
  auto le16 = [&](uint16_t v) { fputc(v & 0xFF, f); fputc(v >> 8, f); };
  fputc('B', f);
  fputc('M', f);
  le32(uint32_t(54 + rowBytes * H));
  le32(0);
  le32(54);
  le32(40);
  le32(uint32_t(W));
  le32(uint32_t(H));
  le16(1);
  le16(24);
  le32(0);
  le32(uint32_t(rowBytes * H));
  le32(2835);
  le32(2835);
  le32(0);
  le32(0);
  for (int y = H - 1; y >= 0; --y) {
    for (int x = 0; x < W; ++x) {
      const uint16_t c = frame.readPixel(x, y);
      const int r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
      fputc((b << 3) | (b >> 2), f);
      fputc((g << 2) | (g >> 4), f);
      fputc((r << 3) | (r >> 2), f);
    }
  }
  fclose(f);
  fprintf(stderr, "wrote %s\n", opts.shot.c_str());
  return 0;
}

bool parseArgs(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    auto next = [&](std::string& v) {
      if (i + 1 >= argc) return false;
      v = argv[++i];
      return true;
    };
    std::string v;
    if (a == "--in" && next(opts.in)) continue;
    if (a == "--out" && next(opts.out)) continue;
    if (a == "--shot" && next(opts.shot)) continue;
    if (a == "--keys" && next(opts.keys)) continue;
    if (a == "--notes" && next(opts.notes)) continue;
    if (a == "--scale" && next(v)) {
      opts.scale = atoi(v.c_str());
      if (opts.scale < 1) opts.scale = 1;
      if (opts.scale > 6) opts.scale = 6;
      continue;
    }
    if (a == "--ms" && next(v)) {
      opts.ms = atoi(v.c_str());
      continue;
    }
    if (a == "--selftest") {
      opts.selftest = true;
      continue;
    }
    if (a == "--list") {
      opts.list = true;
      continue;
    }
    fprintf(stderr,
            "usage: carmi_sim [--in NAME] [--out NAME] [--scale N] [--list] [--selftest]\n"
            "       carmi_sim --shot out.bmp [--keys K1,K2] [--notes 60,64,67] [--ms 900]\n");
    return false;
  }
  return true;
}

}  // namespace

// Plays C-E-G into "CARMI In" from inside this process and counts what comes
// back on "CARMI Out": checks the whole MIDI -> engine -> MIDI path.
int selftest() {
  if (!midiPorts.open("", "")) return 1;
  engine.start(nowUs());
  std::thread engineThread(engineLoop);
  int result = 1;
  try {
    RtMidiOut send;
    RtMidiIn recv;
    auto find = [](RtMidi& p, const char* name) {
      for (unsigned i = 0; i < p.getPortCount(); ++i)
        if (p.getPortName(i).find(name) != std::string::npos) return int(i);
      return -1;
    };
    const int o = find(send, "CARMI In"), i = find(recv, "CARMI Out");
    if (o < 0 || i < 0) throw RtMidiError("CARMI ports not visible", RtMidiError::INVALID_DEVICE);
    send.openPort(unsigned(o));
    recv.openPort(unsigned(i));
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    for (unsigned char n : {60, 64, 67}) {
      const unsigned char on[3] = {0x90, n, 100};
      send.sendMessage(on, 3);
    }
    int ons = 0, offs = 0;
    const uint64_t end = nowUs() + 1000000;
    while (nowUs() < end) {
      std::vector<unsigned char> m;
      recv.getMessage(&m);
      if (m.size() == 3 && (m[0] & 0xF0) == 0x90 && m[2]) {
        fprintf(stderr, "  %4llu ms  note on  %u\n", (unsigned long long)((nowUs() + 1000000 - end) / 1000), m[1]);
        ++ons;
      } else if (m.size() == 3 && ((m[0] & 0xF0) == 0x80 || ((m[0] & 0xF0) == 0x90 && !m[2]))) {
        ++offs;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    for (unsigned char n : {60, 64, 67}) {
      const unsigned char off[3] = {0x80, n, 0};
      send.sendMessage(off, 3);
    }
    fprintf(stderr, "%d note-ons, %d note-offs in 1 s at 120 BPM 1/16 (expect about 8)\n", ons, offs);
    result = ons >= 6 ? 0 : 1;
  } catch (const RtMidiError& e) {
    fprintf(stderr, "selftest: %s\n", e.getMessage().c_str());
  }
  engineRunning = false;
  engineThread.join();
  fprintf(stderr, result == 0 ? "MIDI selftest passed\n" : "MIDI selftest FAILED\n");
  return result;
}

int main(int argc, char** argv) {
  if (!parseArgs(argc, argv)) return 2;
  if (opts.list) {
    sim::SimMidi::listPorts();
    return 0;
  }
  if (!opts.shot.empty()) return screenshot();
  if (opts.selftest) return selftest();

  if (!midiPorts.open(opts.in, opts.out)) return 1;
  fprintf(stderr,
          "CARMI sim: MIDI ports \"CARMI In\" / \"CARMI Out\" are open.\n"
          "Keys: arrows, Return=OK, Backspace=BACK, Tab=PAGE, Space=PLAY, M=MODE, H=HOLD, N=MENU,\n"
          "Shift=SHIFT, [ ]=encoder, /=encoder push, mouse wheel=encoder. Macropad: F13-F24.\n"
          "Long-press Backspace = panic. Close the window to quit.\n");
  engine.start(nowUs());

  // LovyanGFX's own shortcuts (1-6 zoom, L/R rotate) only with Left Option held.
  lgfx::Panel_sdl::setShortcutKeymod(KMOD_LALT);
  lgfx::Panel_sdl::setup();
  keys.install();
  return lgfx::Panel_sdl::main(uiThread);
}
