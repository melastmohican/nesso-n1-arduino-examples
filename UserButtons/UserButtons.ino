#include <Arduino_Nesso_N1.h>

void setup() {
  Serial.begin(115200);
  pinMode(KEY1, INPUT_PULLUP);
  pinMode(KEY2, INPUT_PULLUP);
}

void loop() {
  if (digitalRead(KEY1) == LOW) {
    Serial.println("Button 1 pressed!");
    delay(200); // Simple debounce
  }
  if (digitalRead(KEY2) == LOW) {
    Serial.println("Button 2 pressed!");
    delay(200); // Simple debounce
  }
}