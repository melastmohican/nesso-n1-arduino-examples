#include <Arduino.h>
#include <BLE.h>
#include <Arduino_Nesso_N1.h>

NessoDisplay display;

// Callbacks run in the BLE task, so they only set flags; loop() draws.
volatile bool stateChanged = true;
volatile bool connected = false;
String lastAddress = "";

void drawStatus() {
  display.fillScreen(connected ? TFT_DARKGREEN : TFT_BLACK);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(3);
  display.drawString(connected ? "Connected" : "Advertising", 10, 30);
  display.setTextSize(2);
  if (connected) {
    display.drawString(lastAddress, 10, 75);
  } else {
    display.drawString("Nesso N1 BLE Server", 10, 75);
  }
}

// See https://www.uuidgenerator.net/ to create your own unique UUIDs
static const BLEUUID SERVICE_UUID("72bcdc02-baa8-494f-8718-f8d1f6243a94");

void onClientConnect(BLEServer server, const BLEConnInfo &conn) {
  Serial.printf("Client connected: %s\n", conn.getAddress().toString().c_str());
  lastAddress = conn.getAddress().toString().c_str();
  connected = true;
  stateChanged = true;
}

void onClientDisconnect(BLEServer server, const BLEConnInfo &conn, uint8_t reason) {
  Serial.printf("Client disconnected (reason 0x%02X), restarting advertising\n", reason);
  server.startAdvertising();
  connected = false;
  stateChanged = true;
}

void setup() {
  Serial.begin(115200);
  Serial.println("Starting BLE Server...");

  display.begin();
  display.setRotation(1);

  // 1. Initialize BLE and set the device name
  BTStatus status = BLE.begin("Nesso N1 BLE Server");
  if (!status) {
    Serial.printf("BLE init failed: %s\n", status.toString());
    while (true) delay(1000);
  }

  // 2. Create the BLE Server
  BLEServer server = BLE.createServer();
  server.onConnect(onClientConnect);
  server.onDisconnect(onClientDisconnect);

  // 3. Create a BLE Service using the UUID
  BLEService service = server.createService(SERVICE_UUID);

  // 4. Start the server (this also starts its services)
  status = server.start();
  if (!status) {
    Serial.printf("Server start failed: %s\n", status.toString());
    while (true) delay(1000);
  }

  // 5. Add the service UUID to the advertisement
  BLEAdvertising adv = BLE.getAdvertising();
  adv.addServiceUUID(SERVICE_UUID);

  // 6. Start advertising
  status = adv.start();
  if (!status) {
    Serial.printf("Advertising failed: %s\n", status.toString());
    while (true) delay(1000);
  }

  Serial.println("Device is now advertising. Check for 'Nesso N1 BLE Server' on your phone.");
}

void loop() {
  if (stateChanged) {
    stateChanged = false;
    drawStatus();
  }
  delay(50);
}
