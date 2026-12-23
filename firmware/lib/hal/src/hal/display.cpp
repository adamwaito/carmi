#include "hal/display.h"

namespace carmi::hal {

Display::Display(const DisplayConfig& c) {
  auto b = bus_.config();
  b.spi_host = c.spiHost;
  b.spi_mode = 0;
  b.freq_write = 10000000;  // slow for breadboard bring-up; raise (20-40 MHz) once the picture is stable
  b.freq_read = 10000000;
  b.pin_sclk = c.sck;
  b.pin_mosi = c.mosi;
  b.pin_miso = c.miso;
  b.pin_dc = c.dc;
  bus_.config(b);

  lgfx::Panel_Device& panel = c.st7789 ? static_cast<lgfx::Panel_Device&>(st7789_)
                                        : static_cast<lgfx::Panel_Device&>(ili9341_);
  panel.setBus(&bus_);
  auto p = panel.config();
  p.pin_cs = c.cs;
  p.pin_rst = c.rst;
  p.pin_busy = -1;
  p.panel_width = 240;
  p.panel_height = 320;
  p.memory_width = 240;
  p.memory_height = 320;
  p.offset_rotation = 0;
  p.readable = true;
  p.invert = c.st7789;  // ST7789 panels are usually inverted; ILI9341 not
  p.rgb_order = false;
  p.dlen_16bit = false;
  p.bus_shared = false;  // nothing else on SPI0
  panel.config(p);

  auto l = light_.config();
  l.pin_bl = c.backlight;
  l.invert = false;
  l.freq = 20000;  // above hearing range
  light_.config(l);
  panel.setLight(&light_);

  setPanel(&panel);
}

}  // namespace carmi::hal
