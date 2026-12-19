// Arduino_GFX on the Nesso N1 (ST7789, 240x135).
// Reset and backlight sit behind the I/O expander, so we drive them
// ourselves and give Arduino_GFX no RST/BL pin.
#include <Arduino_Nesso_N1.h>  // expander pins (LCD_RESET, LCD_BACKLIGHT) only, not NessoDisplay
#include <Arduino_GFX_Library.h>

Arduino_DataBus *bus = new Arduino_ESP32SPI(16 /* DC */, 17 /* CS */, 20 /* SCK */, 21 /* MOSI */, GFX_NOT_DEFINED /* MISO */);

Arduino_GFX *gfx = new Arduino_ST7789(
    bus, GFX_NOT_DEFINED /* RST */, 1 /* rotation */, true /* IPS */,
    135 /* width */, 240 /* height */, 52 /* col_offset1 */, 40 /* row_offset1 */,
    53 /* col_offset2 */, 40 /* row_offset2 */);

void setup(void) {
  Serial.begin(115200);
  Serial.println("Arduino_GFX Hello World on Nesso N1");

  pinMode(LCD_RESET, OUTPUT);
  digitalWrite(LCD_RESET, LOW);
  delay(20);
  digitalWrite(LCD_RESET, HIGH);
  delay(120);

  if (!gfx->begin()) Serial.println("gfx->begin() failed!");
  gfx->fillScreen(RGB565_BLACK);

  pinMode(LCD_BACKLIGHT, OUTPUT);
  digitalWrite(LCD_BACKLIGHT, HIGH);

  gfx->setCursor(10, 10);
  gfx->setTextColor(RGB565_RED);
  gfx->println("Hello World!");
  delay(3000);
}

void loop() {
  gfx->setCursor(random(gfx->width()), random(gfx->height()));
  gfx->setTextColor(random(0xffff), random(0xffff));
  gfx->setTextSize(random(4) + 1, random(4) + 1, random(2));
  gfx->println("Hello World!");
  delay(1000);
}
