#pragma once
// A USB keyboard or macropad on the PIO USB host port, decoded into CARMI key
// and encoder events. Runs on core 1 (call begin() from setup1, task() from
// loop1); the native USB port stays a device for the computer.

#include <cstddef>
#include <cstdint>

#include "engine/ring_buffer.h"
#include "ui/hid_keys.h"
#include "ui/input.h"

namespace carmi::hal {

class UsbHostKeys {
 public:
  // Returns false if the CPU clock isn't a multiple of 120 MHz (PIO USB needs it).
  bool begin(uint8_t pinDp);
  void task();

  // Live levels of D+ and D- ("D+ 0, D- 0"), for diagnosing the port. With
  // nothing plugged in both should read 0; a device pulls one of them to 1.
  void lineState(char* out, size_t len) const;

  bool pop(ui::InputEvent& e) { return events_.pop(e); }
  // Bring-up log lines (mounts, raw reports), drained by core 0 to Serial.
  bool popLog(char (&line)[96]);

  // Called from the TinyUSB host callbacks.
  void deviceMounted(uint8_t dev);
  void deviceUnmounted(uint8_t dev);
  void mounted(uint8_t dev, uint8_t instance, uint8_t protocol);
  void unmounted(uint8_t dev, uint8_t instance);
  void report(uint8_t dev, uint8_t instance, const uint8_t* data, uint16_t len);

 private:
  struct LogLine {
    char text[96];
  };
  void log(const char* fmt, ...);

  uint8_t pinDp_ = 0;
  static constexpr int kMaxInstances = 8;
  uint8_t protocol_[kMaxInstances] = {};  // per HID instance (0 none, 1 keyboard, 2 mouse)
  ui::HidKeyboardDecoder decoder_;
  RingBuffer<ui::InputEvent, 64> events_;
  RingBuffer<LogLine, 32> logs_;
};

extern UsbHostKeys usbHostKeys;

}  // namespace carmi::hal
