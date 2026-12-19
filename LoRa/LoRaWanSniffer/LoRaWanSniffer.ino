/*
 * LoRaWAN join sniffer for the Nesso N1 (screen and Serial at 115200 baud).
 *
 * Rotates over the 8 TTN US915 sub-band 2 uplink channels (903.9 to 905.3 MHz) and uses channel activity
 * detection at SF10 / 125 kHz (the join data rate) to report that another device is sending a LoRa preamble.
 * After a hit it tries to receive the packet and prints it as hex; a LoRaWAN join request starts with 00.
 * One bar per channel (8 to 15) shows how many hits it has seen. KEY1 clears the counters.
 *
 * Use it with a second board that is trying to join, to check that the second board really transmits.
 * Activity detection also reacts to noise, so a few stray hits are normal.
 */
#include <Arduino_Nesso_N1.h>
#include <RadioLib.h>

SX1262 radio = new Module(LORA_CS, LORA_IRQ, RADIOLIB_NC, LORA_BUSY);
NessoDisplay display;

const float BASE = 903.9f, STEP = 0.2f;
uint32_t hits[8] = {0};
uint32_t scans = 0, packets = 0;
String lastLine = "waiting...";
uint32_t lastDraw = 0;

void draw() {
  display.fillScreen(TFT_BLACK);
  display.setTextSize(1);
  display.setTextColor(TFT_CYAN, TFT_BLACK);
  display.drawString("LoRaWAN sniffer  US915 sb2  SF10", 4, 4);
  uint32_t mx = 1;
  for (int i = 0; i < 8; i++) if (hits[i] > mx) mx = hits[i];
  for (int i = 0; i < 8; i++) {
    int h = (int)(70UL * hits[i] / mx);
    int x = 8 + i * 29;
    display.fillRect(x, 95 - h, 22, h, TFT_GREEN);
    display.setTextColor(TFT_WHITE, TFT_BLACK);
    display.drawString(String(8 + i), x + 5, 99);
    display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    display.drawString(String(hits[i]), x + 3, 22);
  }
  display.setTextColor(TFT_YELLOW, TFT_BLACK);
  display.drawString(lastLine, 4, 116);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  display.begin();
  display.setRotation(1);

  pinMode(LORA_ENABLE, OUTPUT);
  digitalWrite(LORA_ENABLE, LOW);
  delay(10);
  digitalWrite(LORA_ENABLE, HIGH);
  delay(10);
  pinMode(LORA_LNA_ENABLE, OUTPUT);
  digitalWrite(LORA_LNA_ENABLE, HIGH);
  pinMode(LORA_ANTENNA_SWITCH, OUTPUT);
  digitalWrite(LORA_ANTENNA_SWITCH, HIGH);

  ConfigLoRa_t config;
  config.frequency = RADIOLIB_UNIT_MEGA(903.9);
  config.spreadingFactor = 10;
  config.bandwidth = RADIOLIB_UNIT_KILO(125);
  config.syncWord = 0x34;
  int16_t st = radio.begin(config);
  Serial.printf("radio.begin: %d\n", st);
  if (st != RADIOLIB_ERR_NONE) {
    lastLine = "radio fail " + String(st);
    draw();
    while (true) delay(1000);
  }
  radio.setDio2AsRfSwitch(true);
  draw();
}

void loop() {
  if (digitalRead(KEY1) == LOW) {
    memset(hits, 0, sizeof(hits));
    packets = 0;
    lastLine = "cleared";
    draw();
    delay(300);
  }
  for (int ch = 0; ch < 8; ch++) {
    radio.setFrequency(BASE + STEP * ch);
    int16_t r = radio.scanChannel();
    scans++;
    if (r == RADIOLIB_LORA_DETECTED) {
      hits[ch]++;
      Serial.printf("[%lu ms] preamble on %.1f MHz, listening...\n", millis(), BASE + STEP * ch);
      uint8_t buf[64];
      int16_t rs = radio.receive(buf, sizeof(buf), 700000);
      if (rs == RADIOLIB_ERR_NONE) {
        size_t n = radio.getPacketLength();
        packets++;
        Serial.printf("  PACKET %u bytes, RSSI %.0f SNR %.1f: ", (unsigned)n, radio.getRSSI(), radio.getSNR());
        for (size_t i = 0; i < n; i++) Serial.printf("%02X", buf[i]);
        if (n >= 18 && buf[0] == 0x00) Serial.print("  <- join request");
        Serial.println();
        lastLine = "ch" + String(8 + ch) + " pkt " + String(n) + "B " + String(radio.getRSSI(), 0) + "dBm";
      } else {
        lastLine = "ch" + String(8 + ch) + " hit, no packet";
      }
      draw();
    }
  }
  if (millis() - lastDraw > 2000) {
    lastDraw = millis();
    draw();
  }
}
