#include <Arduino_Nesso_N1.h>

NessoDisplay display;
NessoTouch touch;

void setup() {
  display.begin();
  touch.begin();
  
  display.setRotation(1); // Set to landscape mode
  display.fillScreen(TFT_BLACK);

  display.setTextDatum(MC_DATUM);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(2);

  display.drawString("Touch the screen", display.width() / 2, display.height() / 2);
}

void loop() {
  int16_t x, y;

  // Check if the screen is being touched
  if (touch.read(x, y)) {
    // Clear the screen
    display.fillScreen(TFT_BLACK);
    
    // Draw a circle at the touch point
    display.fillCircle(x, y, 5, TFT_WHITE);

    // Display coordinates
    String coords = "X:" + String(x) + " Y:" + String(y);
    display.drawString(coords, display.width() / 2, display.height() / 2);
  }
  
  delay(20);
}