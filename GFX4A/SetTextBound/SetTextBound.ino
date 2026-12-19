// Port of Waveshare GFX4A/SetTextBound to the Nesso N1 (Arduino_GFX, ST7789 240x135).
// The text box is widened to use the 240x135 screen; text wraps inside it.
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

static const char *TEXT = "Arduino has over the years released over 100 hardware products: boards, shields, carriers, kits and other accessories. In this page, you will find an overview of all active Arduino hardware, including the Nano, MKR and Classic families.";

void setup(void) {
  Serial.begin(115200);
  Serial.println("Arduino_GFX Set Text Bound on Nesso N1");

  nessoPanelOn();
  if (!gfx->begin()) Serial.println("gfx->begin() failed!");
  nessoBacklightOn();

  gfx->fillScreen(RGB565_BLACK);
  gfx->drawRect(10, 10, 220, 115, RGB565_WHITE);
  gfx->setTextBound(12, 12, 216, 111);  // x, y, w, h: text is clipped and wrapped inside this box
  gfx->setCursor(30, 12);
  gfx->setTextColor(RGB565_WHITE);
  gfx->println(TEXT);

  delay(5000);
}

void loop() {
  gfx->fillRect(12, 12, 216, 111, RGB565_BLACK);
  gfx->setCursor(30, 12);
  gfx->setTextColor(random(0xffff), random(0xffff));
  gfx->setTextSize(random(4) + 1 /* x scale */, random(4) + 1 /* y scale */, random(2) /* pixel_margin */);
  gfx->println(TEXT);

  delay(1000);
}
