#include <Arduino_Nesso_N1.h>

NessoDisplay display;

void setup() {
  display.begin();
  display.setRotation(1);
  display.fillScreen(TFT_BLACK);

  // Draw a red rectangle outline
  display.drawRect(10, 10, 100, 50, TFT_RED);

  // Draw a filled green circle
  display.fillCircle(180, 60, 30, TFT_GREEN);

  // Draw a blue diagonal line
  display.drawLine(0, 0, display.width(), display.height(), TFT_BLUE);
}

void loop() {
}
