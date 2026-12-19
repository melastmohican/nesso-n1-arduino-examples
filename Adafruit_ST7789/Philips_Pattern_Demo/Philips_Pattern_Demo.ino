/*
 * Philips PM5544 Test Pattern Demo, port of the Waveshare RP2350 sketch to the Nesso N1 (Adafruit ST7789).
 *
 * Shows the classic Philips PM5544 TV test pattern.
 * Wikipedia: https://en.wikipedia.org/wiki/Philips_circle_pattern
 * The source picture is 4:3, so it is shown 180x135 in the middle of the 240x135 screen
 * (black bars left and right) to keep the circles round. Regenerate pattern.h with generate_pattern.py.
 */
#include <Arduino_Nesso_N1.h>  // expander pins (LCD_RESET, LCD_BACKLIGHT) only, not NessoDisplay
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include "pattern.h"

// Nesso N1: ST7789 240x135 on the default SPI bus (SCK 20, MOSI 21).
// Reset and backlight sit behind the I/O expander, so the library gets no RST pin.
#define TFT_CS 17
#define TFT_DC 16
#define TFT_RST -1

#define PATTERN_W 180
#define PATTERN_H 135

Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, TFT_CS, TFT_DC, TFT_RST);

void setup() {
  Serial.begin(115200);
  Serial.println("Philips PM5544 Test Pattern Demo (Nesso N1)");

  pinMode(LCD_RESET, OUTPUT);
  digitalWrite(LCD_RESET, LOW);
  delay(20);
  digitalWrite(LCD_RESET, HIGH);
  delay(120);

  tft.init(135, 240);  // ST7789 135x240, the library applies the panel offsets
  tft.setRotation(1);  // landscape, 240x135
  tft.invertDisplay(true);

  tft.fillScreen(ST77XX_BLACK);
  tft.drawRGBBitmap((240 - PATTERN_W) / 2, 0, pattern_bitmap, PATTERN_W, PATTERN_H);

  pinMode(LCD_BACKLIGHT, OUTPUT);
  digitalWrite(LCD_BACKLIGHT, HIGH);
  Serial.println("Pattern rendered.");
}

void loop() {
  delay(1000);  // the pattern is static
}
