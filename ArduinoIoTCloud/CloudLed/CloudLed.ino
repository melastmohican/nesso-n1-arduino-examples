#include <Arduino_Nesso_N1.h>
#include "thingProperties.h"

NessoDisplay display;

// Draw a light bulb on the 240x135 screen: yellow with rays when on, light grey when off
void drawBulb(bool on) {
  display.fillScreen(TFT_BLACK);

  const uint16_t glass = on ? TFT_YELLOW : TFT_LIGHTGREY;
  const int cx = 120, cy = 55;
  if (on) {
    // Glow rays
    for (int i = 0; i < 8; i++) {
      float a = i * PI / 4;
      display.drawLine(cx + cos(a) * 42, cy + sin(a) * 42,
                       cx + cos(a) * 56, cy + sin(a) * 56, TFT_YELLOW);
    }
  }
  // Glass
  display.fillCircle(cx, cy, 34, glass);
  display.fillCircle(cx - 10, cy - 12, 8, TFT_WHITE);  // highlight
  display.fillRect(cx - 14, cy + 24, 28, 14, glass);  // neck
  // Screw base
  display.fillRect(cx - 15, cy + 38, 30, 8, on ? TFT_LIGHTGREY : TFT_DARKGREY);
  display.fillRect(cx - 15, cy + 48, 30, 8, TFT_DARKGREY);
  display.fillRect(cx - 7, cy + 58, 14, 5, on ? TFT_LIGHTGREY : TFT_DARKGREY);
}

void setup() {
  Serial.begin(115200);
  delay(1500); // Wait for Serial Monitor

  // Initialize the Nesso N1 built-in LED
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);  // off (inverted logic)

  // Initialize the display (landscape 240x135), start blank
  display.begin();
  display.setRotation(1);
  drawBulb(false);
  
  // Initialize Cloud properties and connection
  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  
  // Set debug level to see connection status in Serial Monitor
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();
}

void loop() {
  ArduinoCloud.update();
}

// This function is called whenever the 'led' variable changes in the Cloud
void onLedChange() {
  // The Nesso N1 LED uses inverted logic (LOW is ON)
  if (led) {
    digitalWrite(LED_BUILTIN, LOW);
  } else {
    digitalWrite(LED_BUILTIN, HIGH);
  }
  drawBulb(led);
}