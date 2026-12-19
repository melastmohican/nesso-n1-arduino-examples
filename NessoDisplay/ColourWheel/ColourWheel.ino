// Arc drawing example - draw a colour wheel

#include <Arduino_Nesso_N1.h>
NessoDisplay tft;

uint16_t colors[12];

// Blend fg over bg (alpha 0..255) in RGB565. TFT_eSPI has this built in, LovyanGFX does not.
static uint16_t alphaBlend(uint8_t alpha, uint16_t fg, uint16_t bg) {
  uint32_t r = (((fg >> 11) & 0x1F) * alpha + ((bg >> 11) & 0x1F) * (255 - alpha)) / 255;
  uint32_t g = (((fg >> 5) & 0x3F) * alpha + ((bg >> 5) & 0x3F) * (255 - alpha)) / 255;
  uint32_t b = ((fg & 0x1F) * alpha + (bg & 0x1F) * (255 - alpha)) / 255;
  return (r << 11) | (g << 5) | b;
}

// -------------------------------------------------------------------------
// Setup
// -------------------------------------------------------------------------
void setup(void) {
  Serial.begin(115200);
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  // Create the outer ring colours
  for (uint8_t c = 0; c < 2; c++) {
    colors[c + 10] = alphaBlend(128 + c * 127, TFT_RED,     TFT_MAGENTA);
    colors[c +  8] = alphaBlend(128 + c * 127, TFT_MAGENTA, TFT_BLUE);
    colors[c +  6] = alphaBlend(128 + c * 127, TFT_BLUE,    TFT_GREEN);
    colors[c +  4] = alphaBlend(128 + c * 127, TFT_GREEN,   TFT_YELLOW);
    colors[c +  2] = alphaBlend(128 + c * 127, TFT_YELLOW,  TFT_ORANGE);
    colors[c +  0] = alphaBlend(128 + c * 127, TFT_ORANGE,  TFT_RED);
  }
}

// -------------------------------------------------------------------------
// Main loop
// -------------------------------------------------------------------------
void loop() {
  uint16_t rDelta = (tft.height() - 1) / 5;
  uint16_t x = tft.width() / 2;
  uint16_t y = tft.height() / 2;

  // Draw rings as a series of arcs, increasingly blend colour with white towards middle
  for (uint16_t i = 5; i > 0; i--) {
    for (uint16_t angle = 0; angle <= 330; angle += 30) {
      uint16_t radius = i * rDelta;
      uint16_t wheelColor = alphaBlend((i * 255.0)/5.0, colors[angle / 30], TFT_WHITE);
      // TFT_eSPI measures angles from 6 o'clock, LovyanGFX from 3 o'clock, hence the + 90
      tft.fillArc(x, y, radius, radius - rDelta, angle + 90, angle + 120, wheelColor);
    }
  }

  while (1) delay(100);
}
