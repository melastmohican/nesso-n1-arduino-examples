// Port of Waveshare GFX4A/Zermatt to the Nesso N1 (Arduino_GFX, ST7789 240x135).
// The 456x280 JPG was centre-cropped to 16:9 and resized to 240x135 RGB565 (Zermatt_240x135.c).
#include "Zermatt_240x135.c"
#include <Arduino_Nesso_N1.h>  // expander pins (LCD_RESET, LCD_BACKLIGHT) only, not NessoDisplay
#include <Arduino_GFX_Library.h>

// Nesso N1: ST7789 240x135 on SPI. Reset/backlight live on the I/O expander.
Arduino_DataBus *bus = new Arduino_ESP32SPI(16 /* DC */, 17 /* CS */, 20 /* SCK */, 21 /* MOSI */, GFX_NOT_DEFINED);
Arduino_GFX *output_display = new Arduino_ST7789(
    bus, GFX_NOT_DEFINED /* RST */, 1 /* rotation */, true /* IPS */,
    135, 240, 52, 40, 53, 40);

// Full-screen in-RAM canvas (240x135x2 = 64 KB): draw off-screen, flush once per frame.
Arduino_Canvas *gfx = new Arduino_Canvas(240, 135, output_display, 0, 0);

static void nessoPanelOn() {
  pinMode(LCD_RESET, OUTPUT);
  digitalWrite(LCD_RESET, LOW);
  delay(20);
  digitalWrite(LCD_RESET, HIGH);
  delay(120);
}
static void nessoBacklightOn() {
  pinMode(LCD_BACKLIGHT, OUTPUT);
  digitalWrite(LCD_BACKLIGHT, HIGH);
}

void setup() {
  Serial.begin(115200);
  Serial.println("Arduino_GFX Zermatt on Nesso N1");

  nessoPanelOn();
  if (!gfx->begin()) Serial.println("gfx->begin() failed!");
  nessoBacklightOn();

  gfx->draw16bitRGBBitmap(0, 0, (uint16_t *)Zermat_240x135_map, 240, 135);
  gfx->flush();
}

void loop() {}
