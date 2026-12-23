// CARMI firmware for the Pico 2.
//
// Core 0: serial MIDI in -> engine -> serial MIDI out, the USB serial log, and
//         keys typed into the serial monitor (ui::SerialKeyDecoder).
// Core 1: USB host keys (macropad) and serial keys -> ui::App -> framebuffer -> LCD.
// The cores talk only through SPSC queues, exactly as in the simulator
// (src/sim/main.cpp): EngineCommand from the UI, EngineSnapshot back.

#include <Adafruit_TinyUSB.h>
#include <Arduino.h>

#include <atomic>
#include <cstdarg>
#include <cstdio>

#if !__has_include("pins.h")
#error "Create firmware/src/pins.h (see docs/STATUS.md for the pin map)."
#endif
#include "pins.h"

#include "engine/engine.h"
#include "gfx/lgfx_canvas.h"
#include "hal/display.h"
#include "hal/serial_midi.h"
#include "hal/timebase.h"
#include "hal/usb_host_keys.h"
#include "ui/serial_keys.h"
#include "ui/ui.h"

using namespace carmi;
using hal::nowUs;

namespace {

// --- shared between the cores -----------------------------------------------

RingBuffer<EngineCommand, 64> toEngine;   // core 1 -> core 0
RingBuffer<EngineSnapshot, 8> toUi;        // core 0 -> core 1
struct LogLine {
  char text[96];
};
RingBuffer<LogLine, 32> core1Log;          // core 1 -> core 0 (Serial)
RingBuffer<ui::InputEvent, 64> serialKeys; // core 0 -> core 1: keys typed in the serial monitor
ui::AppInit appInit;                       // written by core 0 before core0Ready
std::atomic<bool> core0Ready{false};

void log1(const char* fmt, ...) {
  LogLine l;
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(l.text, sizeof l.text, fmt, ap);
  va_end(ap);
  core1Log.push(l);
}

// --- core 0 --------------------------------------------------------------------

Engine engine;
hal::SerialMidiPort midiPort(MIDI_UART);
uint64_t nextSnapUs = 0;
ui::SerialKeyDecoder serialKeyDecoder;

// The first log lines (display ID, USB host, ...) are printed before a serial
// monitor is usually open, so keep a copy and reprint them when '?' is typed.
constexpr size_t kBootLines = 12;
LogLine bootLog[kBootLines];
size_t bootLogCount = 0;

void printLog(const char* text) {
  Serial.println(text);
  if (bootLogCount < kBootLines) snprintf(bootLog[bootLogCount++].text, sizeof bootLog[0].text, "%s", text);
}

void reprintBootLog() {
  Serial.println("--- startup log ---");
  for (size_t i = 0; i < bootLogCount; ++i) Serial.println(bootLog[i].text);
  char lines[96];
  hal::usbHostKeys.lineState(lines, sizeof lines);
  Serial.println(lines);
  Serial.println("--- end (keys: arrows, Return, Backspace, Tab, Space, m h n s [ ] / !) ---");
}

void readSerialKeys(uint64_t now) {
  ui::InputEvent ev[8];
  size_t n = serialKeyDecoder.poll(now, ev, 8);
  for (size_t i = 0; i < n; ++i) serialKeys.push(ev[i]);
  while (Serial.available() > 0) {
    const char c = char(Serial.read());
    if (c == '?') {
      reprintBootLog();
      continue;
    }
    n = serialKeyDecoder.feed(c, now, ev, 8);
    for (size_t i = 0; i < n; ++i) serialKeys.push(ev[i]);
  }
}

// --- core 1 --------------------------------------------------------------------

hal::Display lcd(hal::DisplayConfig{LCD_SPI_HOST, PIN_LCD_SCK, PIN_LCD_MOSI, PIN_LCD_MISO, PIN_LCD_CS, PIN_LCD_DC,
                                    PIN_LCD_RST, PIN_LCD_BL, LCD_IS_ST7789 != 0, LCD_ROTATION});
lgfx::LGFX_Sprite* frame = nullptr;
gfx::LgfxCanvas* canvas = nullptr;
ui::App* app = nullptr;
uint64_t lastDrawUs = 0;
constexpr uint64_t kMinFrameUs = 33000;  // ~30 fps cap while animating

}  // namespace

// ================================ core 0 ==========================================

void setup() {
  Serial.begin(115200);  // USB CDC: bring-up log
  midiPort.begin(PIN_MIDI_TX, PIN_MIDI_RX);

  appInit.lanes[0] = engine.lane(0);
  appInit.lanes[1] = engine.lane(1);
  appInit.tempo = engine.tempo();
  appInit.keyScale = engine.keyScale;
  // No transport key needed to start: the internal clock runs from power-up.
  engine.start(nowUs());
  core0Ready = true;
}

void loop() {
  MidiMsg m;
  while (midiPort.read(m)) engine.midiIn(m, nowUs());
  EngineCommand c;
  while (toEngine.pop(c)) engine.apply(c, nowUs());
  const uint64_t now = nowUs();
  engine.update(now);
  while (engine.popOutput(m)) midiPort.send(m);

  if (now >= nextSnapUs) {
    EngineSnapshot s;
    engine.snapshot(s);
    toUi.push(s);
    nextSnapUs = now + 5000;
  }

  readSerialKeys(now);

  // Logs from core 1 and the USB host.
  LogLine l;
  while (core1Log.pop(l)) printLog(l.text);
  char line[96];
  while (hal::usbHostKeys.popLog(line)) printLog(line);
}

// ================================ core 1 ==========================================

void setup1() {
  while (!core0Ready.load()) delay(1);

  // Display first: LovyanGFX claims a free DMA channel, then the USB host is
  // given another free one (it claims its own channel).
  lcd.init();
  lcd.setRotation(LCD_ROTATION);
  lcd.setBrightness(200);
  const uint32_t id04 = lcd.readId04(), idD3 = lcd.readIdD3();
  log1("Display: ID 0x04 = %08lx, 0xD3 = %08lx (configured as %s)", (unsigned long)id04, (unsigned long)idD3,
       LCD_IS_ST7789 ? "ST7789" : "ILI9341");
  if ((idD3 & 0xFFFF) == 0x9341 || ((idD3 >> 8) & 0xFFFF) == 0x9341)
    log1("Display: looks like ILI9341");
  else if ((id04 & 0xFFFF00) == 0x858500 || ((id04 >> 8) & 0xFFFF00) == 0x858500)
    log1("Display: looks like ST7789 -> set LCD_IS_ST7789 1 in pins.h");
  else
    log1("Display: ID not recognised (check SDO/MISO wiring); trying the configured driver");

  hal::usbHostKeys.begin(PIN_USB_HOST_DP);

  frame = new lgfx::LGFX_Sprite(&lcd);
  frame->setColorDepth(16);
  if (!frame->createSprite(ui::App::kWidth, ui::App::kHeight)) log1("Display: framebuffer allocation failed");
  canvas = new gfx::LgfxCanvas(*frame);
  app = new ui::App(appInit);
  log1("CARMI: UI running on core 1");
}

void loop1() {
  hal::usbHostKeys.task();
  const uint64_t now = nowUs();

  ui::InputEvent e;
  while (hal::usbHostKeys.pop(e) || serialKeys.pop(e)) {
    app->handle(e, now);
    log1("key: %s %s", e.type == ui::InputEvent::Type::Turn ? "TURN" : ui::keyName(e.key),
         e.type == ui::InputEvent::Type::KeyDown       ? "down"
         : e.type == ui::InputEvent::Type::KeyUp       ? "up"
         : e.type == ui::InputEvent::Type::Turn        ? (e.delta > 0 ? "+1" : "-1")
         : e.type == ui::InputEvent::Type::EncoderDown ? "(encoder) down"
                                                       : "(encoder) up");
  }

  EngineSnapshot s;
  bool got = false;
  while (toUi.pop(s)) got = true;
  if (got) app->setSnapshot(s);
  app->update(now);

  EngineCommand c;
  while (app->popCommand(c)) toEngine.push(c);

  if (app->needsRedraw(now) && now - lastDrawUs >= kMinFrameUs) {
    app->draw(*canvas, now);
    frame->pushSprite(0, 0);
    lastDrawUs = now;
  }
}
