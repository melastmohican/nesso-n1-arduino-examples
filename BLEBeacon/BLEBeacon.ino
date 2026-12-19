// Arduino Nesso N1 BLE beacon
// Port of XIAO nRF54LM20A beacon (Bluefruit BLEBeacon example) to the esp32 core 4.x BLE.h API.
// Same payload: manufacturer 0x0059 (Nordic), UUID 01122334-4556-6778-899a-abbccddeeff0,
// major 0x0102, minor 0x0304, RSSI @ 1 m = -54 dBm. Name goes in the scan response.
// Detect it with the "nRF Connect" app or the BLEActiveScanner sketch.

#include <Arduino_Nesso_N1.h>
#include <BLE.h>

#define MANUFACTURER_ID 0x0059
static const BLEUUID BEACON_UUID("01122334-4556-6778-899a-abbccddeeff0");
static const char *BEACON_NAME = "Nesso N1 Beacon";

NessoDisplay display;

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  display.fillScreen(TFT_BLACK);

  Serial.println("Nesso N1 BLE Beacon");
  Serial.println("-------------------");

  BTStatus status = BLE.begin(BEACON_NAME);
  if (!status) {
    Serial.printf("BLE init failed: %s\n", status.toString());
    display.setTextColor(TFT_RED);
    display.setTextSize(3);
    display.drawString("BLE FAIL", 10, 50);
    while (true) delay(1000);
  }

  BLEBeacon beacon;
  beacon.setManufacturerId(MANUFACTURER_ID);
  beacon.setProximityUUID(BEACON_UUID);
  beacon.setMajor(0x0102);
  beacon.setMinor(0x0304);
  beacon.setSignalPower(-54);

  BLEAdvertising adv = BLE.getAdvertising();
  BLEAdvertisementData advData = beacon.getAdvertisementData();
  advData.setFlags(BLEAdvFlag::GeneralDisc | BLEAdvFlag::BrEdrNotSupported);
  adv.setAdvertisementData(advData);

  // Not enough room for the name in the beacon packet, so put it in the scan response
  BLEAdvertisementData scanResp;
  scanResp.setName(BEACON_NAME);
  adv.setScanResponseData(scanResp);

  adv.setType(BLEAdvType::ScannableUndirected);   // beacon + scan response (name)
  adv.setInterval(100, 100);            // ms
  status = adv.start();
  if (!status) {
    Serial.printf("Advertising failed: %s\n", status.toString());
    while (true) delay(1000);
  }

  Serial.println("Broadcasting beacon, open your beacon app to test");
  Serial.printf("UUID: %s\n", BEACON_UUID.toString().c_str());
  Serial.println("Major: 0x0102, Minor: 0x0304");

  display.setTextColor(TFT_WHITE);
  display.setTextSize(2);
  display.drawString("BLE Beacon", 10, 6);
  display.setTextColor(TFT_GREEN);
  display.setTextSize(3);
  display.drawString("Broadcasting", 10, 32);
  display.setTextSize(1);
  display.setTextColor(TFT_LIGHTGREY);
  display.drawString(BEACON_NAME, 10, 72);
  display.drawString("Mfr 0x0059  Major 0x0102  Minor 0x0304", 10, 88);
  display.drawString("UUID 01122334-4556-6778-", 10, 104);
  display.drawString("     899a-abbccddeeff0", 10, 116);
}

void loop() {
  delay(1000);
}
