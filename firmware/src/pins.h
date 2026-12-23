#pragma once
// Pico 2 pin assignments for the breadboard prototype (agreed 2026-11-29).
// GPIO numbers; physical pin numbers in the comments.

// MIDI: Arduino-style MIDI shield (6N138) powered from 3V3 OUT (pin 36).
#define MIDI_UART Serial1   // UART0
#define PIN_MIDI_TX 0       // pin 1  -> shield TX/D1
#define PIN_MIDI_RX 1       // pin 2  <- shield RX/D0

// Display: 2.8" 240x320 SPI TFT "V1.2", powered from VBUS (pin 40), J1 open.
#define LCD_SPI_HOST 0      // SPI0
#define PIN_LCD_MISO 16     // pin 21 <- SDO(MISO)
#define PIN_LCD_CS 17       // pin 22 -> CS
#define PIN_LCD_SCK 18      // pin 24 -> SCK
#define PIN_LCD_MOSI 19     // pin 25 -> SDI(MOSI)
#define PIN_LCD_DC 20       // pin 26 -> DC
#define PIN_LCD_RST 21      // pin 27 -> RESET
#define PIN_LCD_BL 22       // pin 29 -> LED (backlight, switched by Q1 on the module)
#define LCD_ROTATION 1      // landscape; 3 if the screen is upside down
// Controller: the bring-up log prints its ID. Set to 1 if it reports ST7789.
#define LCD_IS_ST7789 0

// USB host for the macropad (PIO USB). D- is always the next GPIO.
#define PIN_USB_HOST_DP 26  // pin 31 -> USB breakout D+
                            // pin 32 (GP27) -> USB breakout D-
                            // VBUS (pin 40) and GND (pin 33) -> breakout VBUS / GND

// GP2-GP15: reserved for the custom PCB's keys and encoder (not assigned yet).