// Port of Waveshare GFX4A/U8g2FontHelloWorld to the Nesso N1 (Arduino_GFX + U8g2 fonts).
// Shows what Arduino_GFX offers that NessoDisplay doesn't: the whole U8g2 font catalogue.
#include <Arduino_Nesso_N1.h>  // expander pins (LCD_RESET, LCD_BACKLIGHT) only, not NessoDisplay
#include <U8g2lib.h>
#include <Arduino_GFX_Library.h>

// Nesso N1: ST7789 240x135 on SPI. Reset/backlight live on the I/O expander.
Arduino_DataBus *bus = new Arduino_ESP32SPI(16 /* DC */, 17 /* CS */, 20 /* SCK */, 21 /* MOSI */, GFX_NOT_DEFINED);
Arduino_GFX *output_display = new Arduino_ST7789(
    bus, GFX_NOT_DEFINED /* RST */, 1 /* rotation */, true /* IPS */,
    135, 240, 52, 40, 53, 40);

// Full-screen in-RAM canvas (240x135x2 = 64 KB), flushed once per frame.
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

/* U8g2 font documentation: https://github.com/olikraus/u8g2/wiki/fntlistall */

void setup(void) {
  Serial.begin(115200);
  Serial.println("Arduino_GFX U8g2 Font Hello World on Nesso N1");

  nessoPanelOn();
  if (!gfx->begin()) Serial.println("gfx->begin() failed!");
  nessoBacklightOn();

  gfx->fillScreen(RGB565_BLACK);
  gfx->setCursor(10, 60);  // U8g2 fonts: cursor is the text baseline
  gfx->setFont(u8g2_font_maniac_tr);
  gfx->setTextColor(RGB565_RED);
  gfx->println("Hello World!");
  gfx->flush();
  delay(3000);
}

void loop() {
  gfx->fillScreen(RGB565_BLACK);

  gfx->setCursor(10, 30);
  gfx->setFont(u8g2_font_maniac_tr);
  gfx->setTextColor(RGB565_YELLOW);
  gfx->println("U8g2 Font Test");

  gfx->setCursor(random(0, 40), random(70, 130));
  gfx->setTextColor(random(0xffff));
  gfx->println("Hello World!");

  gfx->flush();
  delay(1000);
}
