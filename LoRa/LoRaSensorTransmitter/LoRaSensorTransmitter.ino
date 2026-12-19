// Arduino Nesso N1 LoRa sensor transmitter
// Port of XIAO nRF54LM20A SX1262_XIAO_TX (Heltec SensorData format):
//   915.0 MHz, BW 125 kHz, SF10, CR 4/5, sync word 0x12, preamble 8
//   12-byte packed payload: chipId[6] + temperature(float) + counter(uint16_t)
// Pairs with SX1262_XIAO_RX or LoRaSensorReceiver.

#include <Arduino_Nesso_N1.h>
#include <RadioLib.h>

SX1262 radio = new Module(LORA_CS, LORA_IRQ, RADIOLIB_NC, LORA_BUSY);
NessoDisplay display;

struct SensorData {
  uint8_t chipId[6];
  float temperature;
  uint16_t counter;
} __attribute__((packed));

static uint8_t g_chipId[6];
static uint16_t g_packetCount = 0;
static char g_idStr[13];

void showStatus(const char *status, uint16_t color, float temp, int bps) {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(2);
  display.drawString("LoRa Sensor TX", 10, 6);
  display.setTextSize(1);
  display.setTextColor(TFT_LIGHTGREY);
  display.drawString(String("ID ") + g_idStr + "  915MHz SF10", 10, 30);
  display.setTextColor(color);
  display.setTextSize(3);
  display.drawString(status, 10, 50);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(2);
  display.drawString("Pkt #" + String(g_packetCount), 10, 88);
  display.drawString(String(temp, 1) + " C", 130, 88);
  if (bps > 0) {
    display.setTextSize(1);
    display.setTextColor(TFT_LIGHTGREY);
    display.drawString(String(bps) + " bps", 10, 118);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  display.begin();
  display.setRotation(1);

  Serial.println("Nesso N1 SX1262 LoRa TX (Heltec SensorData format)");

  // Chip ID = 6-byte efuse MAC
  uint64_t mac = ESP.getEfuseMac();
  for (int i = 0; i < 6; i++) g_chipId[i] = (mac >> (8 * i)) & 0xFF;
  snprintf(g_idStr, sizeof(g_idStr), "%02X%02X%02X%02X%02X%02X",
           g_chipId[0], g_chipId[1], g_chipId[2], g_chipId[3], g_chipId[4], g_chipId[5]);
  Serial.print("Chip ID: ");
  Serial.println(g_idStr);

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
    showStatus("Radio FAIL", TFT_RED, 0, 0);
    while (true);
  }
  radio.setDio2AsRfSwitch(true);
}

void loop() {
  SensorData pkt;
  memcpy(pkt.chipId, g_chipId, sizeof(pkt.chipId));
  pkt.temperature = temperatureRead();  // on-chip temperature, deg C
  pkt.counter = g_packetCount;

  Serial.print("Sending packet #");
  Serial.print(pkt.counter);
  Serial.print(" Temp=");
  Serial.print(pkt.temperature, 2);
  Serial.println(" C ...");
  showStatus("Sending", TFT_YELLOW, pkt.temperature, 0);

  int state = radio.transmit(reinterpret_cast<uint8_t *>(&pkt), sizeof(pkt));

  if (state == RADIOLIB_ERR_NONE) {
    RadioLibTime_t toaUs = radio.getTimeOnAir(sizeof(pkt));
    int bps = (toaUs > 0) ? (int)((sizeof(pkt) * 8ULL * 1000000ULL) / toaUs) : 0;
    Serial.print("TX success! Datarate: ");
    Serial.print(bps);
    Serial.println(" bps");
    g_packetCount++;
    showStatus("Sent OK", TFT_GREEN, pkt.temperature, bps);
  } else if (state == RADIOLIB_ERR_PACKET_TOO_LONG) {
    Serial.println("TX failed: packet too long!");
    showStatus("TX FAIL", TFT_RED, pkt.temperature, 0);
  } else if (state == RADIOLIB_ERR_TX_TIMEOUT) {
    Serial.println("TX failed: timeout!");
    showStatus("TX timeout", TFT_RED, pkt.temperature, 0);
  } else {
    Serial.print("TX failed, code ");
    Serial.println(state);
    showStatus("TX FAIL", TFT_RED, pkt.temperature, 0);
  }

  delay(3000);
}
