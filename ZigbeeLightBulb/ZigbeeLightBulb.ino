#ifndef ZIGBEE_MODE_ED
#error "Zigbee end device mode is not selected in Tools->Zigbee mode"
#endif

#include <Arduino_Nesso_N1.h>
#include "Zigbee.h"

// Define the Zigbee endpoint for the light
#define ZIGBEE_LIGHT_ENDPOINT 10

// Create a ZigbeeLight object
ZigbeeLight zbLight = ZigbeeLight(ZIGBEE_LIGHT_ENDPOINT);

// Callback function to control the LED
void setLED(bool value) {
  // The built-in LED is active-low, so we invert the logic
  digitalWrite(LED_BUILTIN, !value);
}

void setup() {
  Serial.begin(115200);

  // Initialize the built-in LED
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH); // Start with LED OFF

  // Core 4.x: role() must be the first Zigbee call, before any endpoint setup
  if (!Zigbee.role(ZIGBEE_END_DEVICE)) {
    Serial.println("Zigbee failed to init! Rebooting...");
    delay(1000);
    ESP.restart();
  }

  // Set a manufacturer and model name for the Zigbee device
  zbLight.setManufacturerAndModel("Arduino", "Nesso-Light");

  // Set the callback function that gets called when a command is received
  zbLight.onLightChange(setLED);

  // Add the light endpoint to the Zigbee core
  Zigbee.addEndpoint(&zbLight);

  // Start the Zigbee stack
  if (!Zigbee.begin()) {
    Serial.println("Zigbee failed to start! Rebooting...");
    ESP.restart();
  }
  
  Serial.println("Zigbee started. Waiting to connect to a network...");
}

void loop() {
  // The Zigbee stack runs in the background.
  // The main loop can be used for other tasks or left empty.
  delay(1000);
}