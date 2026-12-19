// Arduino Nesso N1 BLE active scanner
// Port of XIAO nRF54LM20A BleActiveScanner to the esp32 core 4.x BLE.h API.
// Actively scans (sends SCAN_REQ, so names that live in the scan response show up),
// logs address, name, RSSI, TX power, service UUID and manufacturer ID to Serial,
// and lists the strongest devices on the built-in screen.

#include <Arduino_Nesso_N1.h>
#include <BLE.h>

NessoDisplay display;

static const int SCAN_MS = 4000;
static const int MAX_ROWS = 8;
static uint32_t g_scans = 0;

struct Row {
  String label;
  int rssi;
  bool mfg0059;
};

void drawResults(const Row *rows, int n, int total) {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(1);
  display.drawString("BLE active scan #" + String(g_scans) + "   found " + String(total), 4, 3);
  int y = 18;
  for (int i = 0; i < n; i++) {
    display.setTextColor(rows[i].mfg0059 ? TFT_YELLOW : TFT_GREEN);
    String line = String(rows[i].rssi) + " " + rows[i].label;
    display.drawString(line.substring(0, 38), 4, y);
    y += 14;
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  display.begin();
  display.setRotation(1);
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_YELLOW);
  display.setTextSize(2);
  display.drawString("Scanning...", 10, 50);

  Serial.println("\nNesso N1 BleActiveScanner start");
  BTStatus status = BLE.begin("Nesso Scanner");
  Serial.printf("BLE init: %s\n", status ? "OK" : "FAIL");
  if (!status) {
    while (true) delay(1000);
  }

  BLEScan scan = BLE.getScan();
  scan.setActiveScan(true);      // send SCAN_REQ, collect scan responses
  scan.setInterval(100);
  scan.setWindow(99);
  scan.setFilterDuplicates(true);
}

void loop() {
  BLEScan scan = BLE.getScan();
  BLEScan::Results results = scan.startBlocking(SCAN_MS);
  g_scans++;

  Row rows[MAX_ROWS];
  int n = 0;
  int total = results.size();

  Serial.printf("\n--- scan #%lu: %d device(s) ---\n", (unsigned long)g_scans, total);
  for (const BLEAdvertisedDevice &dev : results) {
    String name = dev.haveName() ? dev.getName() : String("(no name)");
    bool m59 = dev.haveManufacturerData() && dev.getManufacturerCompanyId() == 0x0059;

    Serial.printf("%s  RSSI %d dBm", dev.getAddress().toString().c_str(), dev.getRSSI());
    Serial.printf("  \"%s\"", name.c_str());
    if (dev.haveTXPower()) Serial.printf("  TX %d dBm", dev.getTXPower());
    if (dev.haveServiceUUID()) Serial.printf("  Service %s", dev.getServiceUUID().toString().c_str());
    if (dev.haveManufacturerData()) Serial.printf("  Mfg 0x%04X", dev.getManufacturerCompanyId());
    Serial.println(dev.isConnectable() ? "  connectable" : "");

    // keep the strongest MAX_ROWS devices for the screen (insertion by RSSI)
    Row r = {name == "(no name)" ? String(dev.getAddress().toString().c_str()) : name, dev.getRSSI(), m59};
    int pos = n;
    if (n < MAX_ROWS) n++;
    else if (r.rssi <= rows[MAX_ROWS - 1].rssi) continue;
    else pos = MAX_ROWS - 1;
    while (pos > 0 && rows[pos - 1].rssi < r.rssi) {
      rows[pos] = rows[pos - 1];
      pos--;
    }
    rows[pos] = r;
  }
  drawResults(rows, n, total);
}
