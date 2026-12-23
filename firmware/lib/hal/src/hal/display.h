#pragma once
// The SPI LCD through LovyanGFX: ILI9341 or ST7789, hardware SPI with DMA,
// PWM backlight. The UI draws into a RAM sprite (lib/gfx) and pushes it here.

#include <LovyanGFX.hpp>

namespace carmi::hal {

struct DisplayConfig {
  uint8_t spiHost;
  int16_t sck, mosi, miso, cs, dc, rst, backlight;
  bool st7789;  // false: ILI9341
  uint8_t rotation;
};

class Display : public lgfx::LGFX_Device {
 public:
  explicit Display(const DisplayConfig& cfg);

  // Raw bytes from the controller's ID commands, for the bring-up log:
  // 0x04 (RDDID; ST7789 answers 85 85 52) and 0xD3 (ILI9341 answers .. 93 41).
  uint32_t readId04() { return panel()->readCommand(0x04, 0, 4); }
  uint32_t readIdD3() { return panel()->readCommand(0xD3, 0, 4); }

 private:
  lgfx::Bus_SPI bus_;
  lgfx::Panel_ILI9341 ili9341_;
  lgfx::Panel_ST7789 st7789_;
  lgfx::Light_PWM light_;
};

}  // namespace carmi::hal
