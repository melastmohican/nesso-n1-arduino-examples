// Port of Waveshare GFX4A/AsciiTable to the Nesso N1 (Arduino_GFX, ST7789 240x135).
// 256 characters do not fit 135 px tall, so the table is shown as two pages of 128 (0x00-0x7F, 0x80-0xFF).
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

static void drawPage(int page) {
  gfx->fillScreen(RGB565_BLACK);

  gfx->setTextSize(1);
  gfx->setTextColor(RGB565_LIME);
  for (int x = 0; x < 16; x++) {
    gfx->setCursor(14 + x * 8, 2);
    gfx->print(x, 16);
  }
  gfx->setTextColor(RGB565_BLUE);
  for (int y = 0; y < 8; y++) {
    gfx->setCursor(2, 14 + y * 10);
    gfx->print(page * 8 + y, 16);
  }

  unsigned char c = page * 128;
  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 16; x++) {
      gfx->drawChar(14 + x * 8, 14 + y * 10, c++, RGB565_WHITE, RGB565_BLACK);
    }
  }

  gfx->setTextColor(RGB565_YELLOW);
  gfx->setCursor(150, 125);
  gfx->print(page ? "0x80 - 0xFF" : "0x00 - 0x7F");
}

void setup(void) {
  Serial.begin(115200);
  Serial.println("Arduino_GFX AsciiTable on Nesso N1");

  nessoPanelOn();
  if (!gfx->begin()) Serial.println("gfx->begin() failed!");
  nessoBacklightOn();
}

void loop() {
  drawPage(0);
  delay(4000);
  drawPage(1);
  delay(4000);
}
