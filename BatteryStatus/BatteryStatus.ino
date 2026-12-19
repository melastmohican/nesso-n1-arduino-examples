#include <Arduino_Nesso_N1.h>

NessoBattery battery;

void setup() {
  Serial.begin(115200);
  
  // Initialize the battery library
  battery.begin();

  // Enable charging
  battery.enableCharge();
}

void loop() {
  // Read and print battery status
  float voltage = battery.getVoltage();
  uint16_t percentage = battery.getChargeLevel();
  bool charging = (battery.getChargeStatus() == NessoBattery::CHARGING);

  Serial.print("Voltage: ");
  Serial.print(voltage);
  Serial.print(" V, Percentage: ");
  Serial.print(percentage);
  Serial.print(" %, Charging: ");
  Serial.println(charging ? "Yes" : "No");
  
  delay(1000);
}