#include "hal/serial_midi.h"

namespace carmi::hal {

void SerialMidiPort::begin(pin_size_t txPin, pin_size_t rxPin) {
  uart_.setTX(txPin);
  uart_.setRX(rxPin);
  midi_.begin(MIDI_CHANNEL_OMNI);  // opens the UART at 31250 baud
  midi_.turnThruOff();
}

bool SerialMidiPort::read(MidiMsg& m) {
  while (midi_.read()) {
    const uint8_t type = uint8_t(midi_.getType());
    if (type < 0x80 || type >= 0xF0) continue;
    m.status = uint8_t(type | ((midi_.getChannel() - 1) & 0x0F));
    m.data1 = midi_.getData1();
    m.data2 = midi_.getData2();
    return true;
  }
  return false;
}

void SerialMidiPort::send(const MidiMsg& m) {
  midi_.send(::midi::MidiType(m.type()), m.data1, m.data2, ::midi::Channel(m.channel() + 1));
}

}  // namespace carmi::hal
