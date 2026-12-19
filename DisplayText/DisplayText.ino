#include <Arduino_Nesso_N1.h>

NessoDisplay display; // Create a display instance

void setup() {
  display.begin();
  display.setRotation(1); // Set to landscape mode

  // Set text properties
  display.setTextDatum(MC_DATUM); // Middle-Center datum for text alignment
  display.setTextColor(TFT_WHITE, TFT_BLACK); // White text, black background
  display.setTextSize(2);

  // Clear the screen and draw the string
  display.fillScreen(TFT_BLACK);
  display.drawString("Hello, Nesso N1!", display.width() / 2, display.height() / 2);
}

void loop() {
  // Nothing to do in the loop
}