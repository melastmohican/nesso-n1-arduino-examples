/*******************************************************************************
 * PROGMEM Image Viewer (port of Waveshare RP2350 GFX4A/ImgViewerPROGMEM to the Nesso N1)
 * This is a simple PROGMEM bitmap image viewer example
 * Image Source: https://support.arduino.cc/hc/en-us/articles/360020652100
 *
 * How to create custom image:
 * 1. Open image in the GIMP
 * 2. Resize image to fit for the display and MCU memory
 * 3. Export Image as C-Source
 * 4. Uncheck all option and check "Save as RGB565 (16-bit)"
 * 5. Revise exported file just like "Arduino_UNO_Rev3_Ok.c"
 ******************************************************************************/
#include "Arduino_UNO_Rev3_Ok.c"
#define IMG_WIDTH 100
#define IMG_HEIGHT 71

#include <Arduino_Nesso_N1.h>  // expander pins (LCD_RESET, LCD_BACKLIGHT) only, not NessoDisplay
#include <Arduino_GFX_Library.h>

// Nesso N1: ST7789 240x135 on SPI. Reset/backlight live on the I/O expander.
Arduino_DataBus *bus = new Arduino_ESP32SPI(16 /* DC */, 17 /* CS */, 20 /* SCK */, 21 /* MOSI */, GFX_NOT_DEFINED);
Arduino_GFX *gfx = new Arduino_ST7789(
    bus, GFX_NOT_DEFINED /* RST */, 1 /* rotation */, true /* IPS */,
    135, 240, 52, 40, 53, 40);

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

void setup()
{
  Serial.begin(115200);
  Serial.println("Arduino_GFX PROGMEM Image Viewer example");

  // Init Display
  nessoPanelOn();
  if (!gfx->begin())
  {
    Serial.println("gfx->begin() failed!");
  }
  gfx->fillScreen(RGB565_BLACK);

  nessoBacklightOn();

  gfx->draw16bitRGBBitmap(0, 0, (uint16_t *)Arduino_UNO_Rev3_Ok, IMG_WIDTH, IMG_HEIGHT);

  delay(5000); // 5 seconds
}

void loop()
{
  int16_t x = random(gfx->width());
  int16_t y = random(gfx->height());
  gfx->draw16bitRGBBitmap(x, y, (uint16_t *)Arduino_UNO_Rev3_Ok, IMG_WIDTH, IMG_HEIGHT);

  delay(1000); // 1 second
}
