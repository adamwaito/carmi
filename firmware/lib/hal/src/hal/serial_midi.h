#pragma once
// DIN/TRS MIDI on a UART, via the FortySevenEffects MIDI Library.
// Converts to and from carmi::MidiMsg. Thru is done by the engine, not here.

#include <Arduino.h>
#include <MIDI.h>

#include "engine/midi.h"

namespace carmi::hal {

class SerialMidiPort {
 public:
  explicit SerialMidiPort(SerialUART& uart) : uart_(uart), transport_(uart), midi_(transport_) {}

  void begin(pin_size_t txPin, pin_size_t rxPin);

  // Next channel voice message, if any. System messages are skipped for now
  // (external clock and transport come later in build step 1).
  bool read(MidiMsg& m);

  void send(const MidiMsg& m);

 private:
  using Transport = ::midi::SerialMIDI<SerialUART>;
  SerialUART& uart_;
  Transport transport_;
  ::midi::MidiInterface<Transport> midi_;
};

}  // namespace carmi::hal
