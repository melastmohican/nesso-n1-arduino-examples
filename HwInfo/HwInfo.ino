/*
  Hardware info for the Arduino Nesso N1 (ESP32-C6)

  Prints chip and system information to the Serial Monitor and the built-in
  screen, and blinks the onboard LED between reports.

  Port of XIAO nRF54LM20A hwinfo/hwinfo.ino (FICR registers replaced by
  ESP32 chip APIs).
*/

#include <Arduino_Nesso_N1.h>

NessoDisplay display;

static String radioFeatures() {
  String f;
#if defined(SOC_WIFI_SUPPORTED)
  f += "WiFi6 ";
#endif
#if defined(SOC_BLE_SUPPORTED)
  f += "BLE ";
#endif
#if defined(SOC_IEEE802154_SUPPORTED)
  f += "Zigbee/Thread ";
#endif
  f += "LoRa(SX1262)";
  return f;
}

static String uptimeString() {
  unsigned long ms = millis();
  char up[32];
  snprintf(up, sizeof(up), "%luh %lum %lus", ms / 3600000UL, (ms / 60000UL) % 60UL, (ms / 1000UL) % 60UL);
  return String(up);
}

static void printReport() {
  uint64_t mac = ESP.getEfuseMac();
  char id[13];
  snprintf(id, sizeof(id), "%012llX", (unsigned long long)(mac & 0xFFFFFFFFFFFFULL));

  float temp = temperatureRead();
  uint32_t heapTotal = ESP.getHeapSize();
  uint32_t heapFree = ESP.getFreeHeap();
  uint32_t heapUsed = heapTotal - heapFree;
  float heapPct = heapTotal > 0 ? heapUsed * 100.0f / heapTotal : 0;

  // --- Serial ---
  Serial.println("Hardware: Arduino Nesso N1");
  Serial.printf("Radio features: %s\n", radioFeatures().c_str());
  Serial.printf("Unique ID: %s\n", id);
  Serial.printf("Chip: %s rev %d, %d core(s)\n", ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores());
  Serial.printf("CPU speed: %u MHz\n", ESP.getCpuFreqMHz());
  Serial.printf("CPU temperature: %.1f C\n", temp);
  Serial.printf("Flash: %u KB, sketch %u KB\n", ESP.getFlashChipSize() / 1024, ESP.getSketchSize() / 1024);
  Serial.printf("Heap usage: %u bytes / %u bytes (%.1f%%)\n", heapUsed, heapTotal, heapPct);
  Serial.printf("SDK version: %s\n", ESP.getSdkVersion());
  Serial.printf("Uptime: %lu ms (%s)\n", millis(), uptimeString().c_str());
  Serial.println("------------------------------");

  // --- Screen (text drawn with a background colour, so no full-screen flicker) ---
  display.setTextSize(1);
  display.setTextColor(TFT_CYAN, TFT_BLACK);
  display.drawString("Arduino Nesso N1   ", 4, 4);
  display.setTextColor(TFT_WHITE, TFT_BLACK);
  char line[64];
  int y = 20;
  const int dy = 14;
  snprintf(line, sizeof(line), "ID   %s          ", id);
  display.drawString(line, 4, y); y += dy;
  snprintf(line, sizeof(line), "Chip %s rev %d, %d core   ", ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores());
  display.drawString(line, 4, y); y += dy;
  snprintf(line, sizeof(line), "CPU  %u MHz  %.1f C     ", ESP.getCpuFreqMHz(), temp);
  display.drawString(line, 4, y); y += dy;
  snprintf(line, sizeof(line), "Flash %u KB (sketch %u KB)   ", ESP.getFlashChipSize() / 1024, ESP.getSketchSize() / 1024);
  display.drawString(line, 4, y); y += dy;
  snprintf(line, sizeof(line), "Heap %u/%u B %.0f%%      ", heapUsed, heapTotal, heapPct);
  display.drawString(line, 4, y); y += dy;
  snprintf(line, sizeof(line), "Up   %s       ", uptimeString().c_str());
  display.drawString(line, 4, y); y += dy;
  display.setTextColor(TFT_GREEN, TFT_BLACK);
  display.drawString(String("Radio ") + radioFeatures() + "   ", 4, y); y += dy;
  display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  display.drawString(String("SDK ") + ESP.getSdkVersion() + "        ", 4, y);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);  // LED off (inverted logic)
  display.begin();
  display.setRotation(1);
  display.fillScreen(TFT_BLACK);
  delay(1500);
}

void loop() {
  printReport();
  digitalWrite(LED_BUILTIN, LOW);   // LED on
  delay(1000);
  digitalWrite(LED_BUILTIN, HIGH);  // LED off
  delay(2000);
}
