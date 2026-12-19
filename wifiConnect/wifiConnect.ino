#include <WiFi.h>
#include "arduino_secrets.h"

void setup() {
  Serial.begin(115200);
  delay(1000); // Give serial a moment to initialize

  Serial.println("Connecting to Wi-Fi...");
  
  // Start Wi-Fi connection
  WiFi.begin(SECRET_WIFI_SSID, SECRET_WIFI_PASS);

  // Wait until the connection is established
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Nothing to do in the loop for this basic example
  delay(1000);
}