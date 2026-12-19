#include <IRremote.h>

void setup() {
  Serial.begin(115200);
  IrSender.begin(IR_TX_PIN);
}

void loop() {
  Serial.println("Sending IR signal...");
  // Send a NEC command: Address 0x01, Command 0x04
  IrSender.sendNEC(0x01, 0x04, 1);
  delay(2000);
}