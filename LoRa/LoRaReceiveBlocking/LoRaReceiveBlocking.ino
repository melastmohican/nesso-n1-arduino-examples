// Arduino Nesso N1 blocking LoRa receiver / sniffer
// Port of XIAO nRF54LM20A SX1262_XIAO_Receive_Blocking.
// Generic ASCII LoRa sniffer: logs payload, RSSI, SNR and frequency error.
// 915.0 MHz, BW 125 kHz, SF7, CR 4/5, sync word 0x12, preamble 8.
// Change LORA_SPREADING_FACTOR to match the transmitter you are listening to.

#include <Arduino_Nesso_N1.h>
#include <RadioLib.h>

#define RF_FREQUENCY            RADIOLIB_UNIT_MEGA(915)
#define LORA_BANDWIDTH_KHZ      125
#define LORA_SPREADING_FACTOR   7
#define LORA_CODING_RATE        5
#define LORA_PREAMBLE_LENGTH    8
#define RX_TIMEOUT_MS           5000UL

SX1262 radio = new Module(LORA_CS, LORA_IRQ, RADIOLIB_NC, LORA_BUSY);
NessoDisplay display;
int received = 0;

void showWaiting() {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(2);
  display.drawString("LoRa Sniffer", 10, 6);
  display.setTextSize(1);
  display.setTextColor(TFT_LIGHTGREY);
  display.drawString("915 MHz  SF" + String(LORA_SPREADING_FACTOR) + "  BW " + String(LORA_BANDWIDTH_KHZ) + " kHz", 10, 30);
  display.setTextColor(TFT_YELLOW);
  display.setTextSize(3);
  display.drawString("Waiting...", 10, 55);
  display.setTextSize(1);
  display.setTextColor(TFT_LIGHTGREY);
  display.drawString("Received " + String(received), 10, 115);
}

void showPacket(const String &str, float rssi, float snr, float ferr) {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_GREEN);
  display.setTextSize(2);
  display.drawString("Packet #" + String(received), 10, 6);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(1);
  display.drawString(str, 10, 32);
  display.drawString("Length    " + String(str.length()) + " bytes", 10, 56);
  display.drawString("RSSI      " + String(rssi, 1) + " dBm", 10, 72);
  display.drawString("SNR       " + String(snr, 1) + " dB", 10, 88);
  display.drawString("Freq err  " + String(ferr, 0) + " Hz", 10, 104);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  display.begin();
  display.setRotation(1);

  pinMode(LORA_ENABLE, OUTPUT);
  digitalWrite(LORA_ENABLE, HIGH);
  pinMode(LORA_LNA_ENABLE, OUTPUT);
  digitalWrite(LORA_LNA_ENABLE, HIGH);
  pinMode(LORA_ANTENNA_SWITCH, OUTPUT);
  digitalWrite(LORA_ANTENNA_SWITCH, HIGH);

  Serial.print("[SX1262] Initializing ... ");
  ConfigLoRa_t config;
  config.frequency = RF_FREQUENCY;
  config.bandwidth = RADIOLIB_UNIT_KILO(LORA_BANDWIDTH_KHZ);
  config.spreadingFactor = LORA_SPREADING_FACTOR;
  config.codingRate = LORA_CODING_RATE;
  config.syncWord = RADIOLIB_LORA_SYNC_WORD_PRIVATE;
  config.power = 14;
  config.preambleLength = LORA_PREAMBLE_LENGTH;

  int state = radio.begin(config);
  if (state == RADIOLIB_ERR_NONE) {
    Serial.println("success!");
  } else {
    Serial.print("failed, code ");
    Serial.println(state);
    display.fillScreen(TFT_BLACK);
    display.setTextColor(TFT_RED);
    display.setTextSize(3);
    display.drawString("Radio FAIL", 10, 50);
    while (true);
  }
  radio.setDio2AsRfSwitch(true);
  showWaiting();
}

void loop() {
  Serial.print("[SX1262] Waiting for incoming transmission ... ");

  String str;
  int state = radio.receive(str, 0, RX_TIMEOUT_MS);

  if (state == RADIOLIB_ERR_NONE) {
    received++;
    float rssi = radio.getRSSI();  // clipped at 0 dBm by the Nesso's LNA at close range
    float snr = radio.getSNR();
    float ferr = radio.getFrequencyError();

    Serial.println("success!");
    Serial.printf("[SX1262] Data:\t\t%s\n", str.c_str());
    Serial.printf("[SX1262] Length:\t%u bytes\n", (unsigned)str.length());
    Serial.printf("[SX1262] RSSI:\t\t%.2f dBm\n", rssi);
    Serial.printf("[SX1262] SNR:\t\t%.2f dB\n", snr);
    Serial.printf("[SX1262] Freq error:\t%.0f Hz\n", ferr);
    showPacket(str, rssi, snr, ferr);
  } else if (state == RADIOLIB_ERR_RX_TIMEOUT) {
    Serial.println("timeout!");
  } else if (state == RADIOLIB_ERR_CRC_MISMATCH) {
    Serial.println("CRC error!");
  } else {
    Serial.print("failed, code ");
    Serial.println(state);
  }
}
