#include <Arduino_Nesso_N1.h>
#include <Matter.h>
// Include WiFi.h only if you plan to use Matter over Wi-Fi
#include <WiFi.h>
#include "arduino_secrets.h"

// --- Transport Layer Configuration ---
// To use Matter over Thread, include the three defines below.
// To use Matter over Wi-Fi, comment out or remove these three defines.
#define CONFIG_ENABLE_CHIPOBLE 1        // Enables BLE for commissioning
#define CHIP_DEVICE_CONFIG_ENABLE_THREAD 1 // Enables the Thread stack
#define CHIP_DEVICE_CONFIG_ENABLE_WIFI 0   // CRITICAL: Disables the Wi-Fi stack
// -------------------------------------


NessoDisplay display;
bool pairingShown = false;

// Extract the "MT:..." payload from the onboarding URL (?data=MT%3A...)
String qrPayloadFromUrl(const String &url) {
  int i = url.indexOf("data=");
  if (i < 0) return String();
  String p = url.substring(i + 5);
  p.replace("%3A", ":");
  p.replace("%3a", ":");
  return p;
}

void showPairingScreen() {
  String payload = qrPayloadFromUrl(Matter.getOnboardingQRCodeUrl());
  if (payload.length() == 0) return;  // codes not ready yet, retry later

  display.fillScreen(TFT_WHITE);
  display.qrcode(payload, 5, 5, 125, 3);
  display.setTextColor(TFT_BLACK);
  display.setTextSize(2);
  display.drawString("Scan to", 140, 10);
  display.drawString("pair", 140, 30);
  display.setTextSize(1);
  display.drawString("Manual code:", 140, 70);
  display.drawString(Matter.getManualPairingCode(), 140, 85);
  pairingShown = true;
}

// Create an On/Off Light Endpoint
MatterOnOffLight OnOffLight;

// This callback function is executed when a Matter controller sends a command
bool setLightOnOff(bool state) {
  Serial.printf("Received Matter command: Light %s\r\n", state ? "ON" : "OFF");
  
  // Control the built-in LED (inverted logic: LOW is ON)
  digitalWrite(LED_BUILTIN, state ? LOW : HIGH);
  
  return true; // Return true to confirm the command was successful
}

void setup() {
  display.begin();
  display.setRotation(1);
  display.fillScreen(TFT_BLACK);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH); // Start with the LED off
  Serial.begin(115200);
  delay(1000);

  // --- For Matter over Wi-Fi only ---
  if (!CHIP_DEVICE_CONFIG_ENABLE_THREAD) {
    Serial.printf("Connecting to %s ", SECRET_WIFI_SSID);
    WiFi.begin(SECRET_WIFI_SSID, SECRET_WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    Serial.println(" Connected");
  }
  // ------------------------------------

  // Initialize the OnOffLight endpoint with an initial state of OFF
  OnOffLight.begin(false);
  // Attach the callback function to handle state changes
  OnOffLight.onChange(setLightOnOff);

  // Start the Matter service.
  Matter.begin();
  
  // If the device was already commissioned, sync its LED state on boot
  if (Matter.isDeviceCommissioned()) {
    Serial.println("Matter Node is already commissioned. Ready for use.");
    setLightOnOff(OnOffLight.getOnOff());
  }
}

void loop() {
  // This block periodically prints the pairing information until the device is commissioned
  if (Matter.isDeviceCommissioned()) {
    if (pairingShown) {  // paired: remove the QR code
      display.fillScreen(TFT_BLACK);
      pairingShown = false;
    }
  } else {
    if (!pairingShown) showPairingScreen();
    static unsigned long lastPrintTime = 0;
    if (millis() - lastPrintTime > 5000) {
      Serial.println("\n----------------------------------------------------");
      Serial.println("Matter Node not commissioned. Waiting for pairing...");
      Serial.printf("Manual pairing code: %s\r\n", Matter.getManualPairingCode().c_str());
      Serial.println("----------------------------------------------------");
      lastPrintTime = millis();
    }
  }
  
  // A small delay is needed to allow background tasks to run
  delay(100);
}