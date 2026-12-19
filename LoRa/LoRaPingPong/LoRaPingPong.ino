// Arduino Nesso N1 LoRa Ping-Pong
// Port of XIAO nRF54LM20A SX1262_XIAO_PingPong (itself a port of the Heltec SX126x_PingPong).
// Wire-compatible with it: 915.0 MHz, BW 125 kHz, SF7, CR 4/5, sync word 0x12, preamble 8,
// variable-length ASCII payload "hello <n>, Rssi : <rssi>".
// Run the same sketch on two boards; each one sends, then listens for the reply.

#include <Arduino_Nesso_N1.h>
#include <RadioLib.h>

#define RF_FREQUENCY       RADIOLIB_UNIT_MEGA(915)  // North America; Europe 868, Asia 433
#define TX_OUTPUT_POWER    5                        // dBm
#define RX_TIMEOUT_MS      3000UL                   // re-TX on timeout to avoid a boot deadlock
#define BUFFER_SIZE        30

SX1262 radio = new Module(LORA_CS, LORA_IRQ, RADIOLIB_NC, LORA_BUSY);
NessoDisplay display;

enum States_t { STATE_RX, STATE_TX };

static char txpacket[BUFFER_SIZE];
static int16_t txNumber = 0;
static int16_t Rssi = 0;
static States_t state = STATE_TX;
static int rxCount = 0;
static String lastTx = "-";
static String lastRx = "-";
static float lastSnr = 0;

// Redraw the status screen (240x135 landscape)
void showStatus(const char *mode, uint16_t color) {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(2);
  display.drawString("LoRa PingPong", 10, 6);
  display.setTextColor(color);
  display.setTextSize(3);
  display.drawString(mode, 10, 32);
  display.setTextSize(1);
  display.setTextColor(TFT_CYAN);
  display.drawString("TX: " + lastTx, 10, 75);
  display.setTextColor(TFT_GREEN);
  display.drawString("RX: " + lastRx, 10, 90);
  display.setTextColor(TFT_LIGHTGREY);
  display.drawString("Received: " + String(rxCount) + "  RSSI " + String(Rssi) +
                     " dBm  SNR " + String(lastSnr, 1), 10, 108);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  display.begin();
  display.setRotation(1);

  Serial.println("Nesso N1 SX1262 PingPong (Heltec/XIAO-compatible)");

  // Power the SX1262, LNA and antenna switch
  pinMode(LORA_ENABLE, OUTPUT);
  digitalWrite(LORA_ENABLE, HIGH);
  pinMode(LORA_LNA_ENABLE, OUTPUT);
  digitalWrite(LORA_LNA_ENABLE, HIGH);
  pinMode(LORA_ANTENNA_SWITCH, OUTPUT);
  digitalWrite(LORA_ANTENNA_SWITCH, HIGH);

  ConfigLoRa_t config;
  config.frequency = RF_FREQUENCY;
  config.bandwidth = RADIOLIB_UNIT_KILO(125);
  config.spreadingFactor = 7;
  config.codingRate = 5;
  config.syncWord = RADIOLIB_LORA_SYNC_WORD_PRIVATE;
  config.power = TX_OUTPUT_POWER;
  config.preambleLength = 8;

  int rc = radio.begin(config);
  if (rc == RADIOLIB_ERR_NONE) {
    Serial.println("radio.begin() success!");
  } else {
    Serial.print("radio.begin() failed, code ");
    Serial.println(rc);
    lastRx = "radio.begin() code " + String(rc);
    showStatus("Radio FAIL", TFT_RED);
    while (true);
  }

  radio.setDio2AsRfSwitch(true);
  state = STATE_TX;
}

void loop() {
  switch (state) {
    case STATE_TX: {
      delay(1000);
      txNumber++;
      snprintf(txpacket, sizeof(txpacket), "hello %d, Rssi : %d", txNumber, Rssi);
      size_t len = strlen(txpacket);
      lastTx = txpacket;

      Serial.print("\r\nsending packet \"");
      Serial.print(txpacket);
      Serial.print("\" , length ");
      Serial.println(len);
      showStatus("Sending", TFT_YELLOW);

      int rc = radio.transmit(reinterpret_cast<uint8_t *>(txpacket), len);
      if (rc == RADIOLIB_ERR_NONE) {
        Serial.println("TX done......");
        // TX is only ~60 ms at SF7; keep "Sending" visible. The peer waits 1 s
        // before replying, so this does not make us miss the answer.
        delay(400);
        state = STATE_RX;
      } else {
        Serial.print("TX failed, code ");
        Serial.println(rc);
        state = STATE_TX;
      }
      break;
    }

    case STATE_RX: {
      Serial.println("into RX mode");
      showStatus("Listening", TFT_ORANGE);
      String rxStr;
      int rc = radio.receive(rxStr, 0, RX_TIMEOUT_MS);

      if (rc == RADIOLIB_ERR_NONE) {
        Rssi = static_cast<int16_t>(radio.getRSSI());
        lastSnr = radio.getSNR();
        rxCount++;
        lastRx = rxStr;

        Serial.print("\r\nreceived packet \"");
        Serial.print(rxStr);
        Serial.print("\" with Rssi ");
        Serial.print(Rssi);
        Serial.print(" , SNR ");
        Serial.print(lastSnr, 1);
        Serial.print(" , length ");
        Serial.println(rxStr.length());
        Serial.println("wait to send next packet");
        showStatus("Received", TFT_GREEN);
        state = STATE_TX;
      } else if (rc == RADIOLIB_ERR_RX_TIMEOUT) {
        Serial.println("RX timeout, retrying TX...");
        state = STATE_TX;
      } else {
        Serial.print("RX failed, code ");
        Serial.println(rc);
        state = STATE_RX;
      }
      break;
    }
  }
}
