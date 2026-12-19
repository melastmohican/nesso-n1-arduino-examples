// Arduino Nesso N1 LoRa sensor receiver
// Port of XIAO nRF54LM20A SX1262_XIAO_RX (Heltec SensorData format):
//   915.0 MHz, BW 125 kHz, SF10, CR 4/5, sync word 0x12, preamble 8
//   12-byte packed payload: chipId[6] + temperature(float) + counter(uint16_t)
// The XIAO's OLED output is replaced by the Nesso's built-in screen.
// Pairs with SX1262_XIAO_TX or LoRaSensorTransmitter.

#include <Arduino_Nesso_N1.h>
#include <RadioLib.h>

SX1262 radio = new Module(LORA_CS, LORA_IRQ, RADIOLIB_NC, LORA_BUSY);
NessoDisplay display;

struct SensorData {
  uint8_t chipId[6];
  float temperature;
  uint16_t counter;
} __attribute__((packed));

static uint16_t g_packetsReceived = 0;
static uint16_t g_packetsError = 0;

void showListening() {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(2);
  display.drawString("LoRa Sensor RX", 10, 6);
  display.setTextSize(1);
  display.setTextColor(TFT_LIGHTGREY);
  display.drawString("915MHz SF10", 10, 30);
  display.setTextColor(TFT_YELLOW);
  display.setTextSize(3);
  display.drawString("Listening", 10, 55);
  display.setTextSize(1);
  display.setTextColor(TFT_LIGHTGREY);
  display.drawString("Received " + String(g_packetsReceived) + "  Errors " + String(g_packetsError), 10, 115);
}

void showPacket(const char *idStr, const SensorData &d, float rssi, float snr) {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_GREEN);
  display.setTextSize(2);
  display.drawString(String("ID ") + idStr, 10, 6);
  display.setTextColor(TFT_WHITE);
  display.drawString("Pkt " + String(d.counter), 10, 32);
  display.drawString(String(d.temperature, 1) + " C", 10, 58);
  display.drawString("RSSI " + String((int)rssi) + " dBm", 10, 84);
  display.drawString("SNR  " + String(snr, 1) + " dB", 10, 108);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  display.begin();
  display.setRotation(1);
  Serial.println("Nesso N1 SX1262 LoRa RX (Heltec SensorData format)");

  pinMode(LORA_ENABLE, OUTPUT);
  digitalWrite(LORA_ENABLE, HIGH);
  pinMode(LORA_LNA_ENABLE, OUTPUT);
  digitalWrite(LORA_LNA_ENABLE, HIGH);
  pinMode(LORA_ANTENNA_SWITCH, OUTPUT);
  digitalWrite(LORA_ANTENNA_SWITCH, HIGH);

  ConfigLoRa_t config;
  config.frequency = RADIOLIB_UNIT_MEGA(915);
  config.bandwidth = RADIOLIB_UNIT_KILO(125);
  config.spreadingFactor = 10;
  config.codingRate = 5;
  config.syncWord = RADIOLIB_LORA_SYNC_WORD_PRIVATE;
  config.power = 14;
  config.preambleLength = 8;

  int state = radio.begin(config);
  if (state == RADIOLIB_ERR_NONE) {
    Serial.println("radio.begin() success!");
  } else {
    Serial.print("radio.begin() failed, code ");
    Serial.println(state);
    display.fillScreen(TFT_BLACK);
    display.setTextColor(TFT_RED);
    display.setTextSize(3);
    display.drawString("Radio FAIL", 10, 50);
    while (true);
  }
  radio.setDio2AsRfSwitch(true);

  showListening();
  Serial.println("Listening for packets...");
}

void loop() {
  uint8_t packet[sizeof(SensorData)];
  int state = radio.receive(packet, sizeof(packet));

  if (state == RADIOLIB_ERR_NONE) {
    size_t packetSize = radio.getPacketLength();
    if (packetSize == sizeof(SensorData)) {
      g_packetsReceived++;

      SensorData data;
      memcpy(&data, packet, sizeof(SensorData));
      float rssi = radio.getRSSI();  // note: clipped at 0 dBm by the Nesso's LNA at close range
      float snr = radio.getSNR();

      char idStr[13];
      snprintf(idStr, sizeof(idStr), "%02X%02X%02X%02X%02X%02X",
               data.chipId[0], data.chipId[1], data.chipId[2],
               data.chipId[3], data.chipId[4], data.chipId[5]);

      Serial.println("\n--- Packet Received ---");
      Serial.printf("Chip ID: %s\n", idStr);
      Serial.printf("Temperature: %.2f C\n", data.temperature);
      Serial.printf("Counter: %u\n", data.counter);
      Serial.printf("RSSI: %.2f dBm\n", rssi);
      Serial.printf("SNR: %.2f dB\n", snr);
      Serial.printf("Total received: %u\n", g_packetsReceived);

      showPacket(idStr, data, rssi, snr);
    } else {
      g_packetsError++;
      Serial.printf("Invalid packet size: %u bytes (expected %u)\n", (unsigned)packetSize, (unsigned)sizeof(SensorData));
      showListening();
    }
  } else if (state == RADIOLIB_ERR_RX_TIMEOUT) {
    // Normal RX timeout, keep listening (keep last packet on screen)
  } else if (state == RADIOLIB_ERR_CRC_MISMATCH) {
    g_packetsError++;
    Serial.println("CRC error!");
  } else {
    g_packetsError++;
    Serial.printf("Receive failed, code %d\n", state);
  }
}
