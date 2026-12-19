#include <Arduino_Nesso_N1.h>
#include <RadioLib.h>

// LoRa® frequency regions
// Europe: 868.0
// North America: 915.0
// Australia: 915.0
// Asia: 433.0

const uint32_t LORA_FREQUENCY = RADIOLIB_UNIT_MEGA(915); // North America

// Match the XIAO nRF54LM20A SX1262_XIAO_LoRaSender / LoRaReceiver sketches:
// BW 125 kHz, SF7, CR 4/5, sync word 0x12, preamble 8

// Initialize the radio module, passing RADIOLIB_NC for the reset pin.
SX1262 radio = new Module(LORA_CS, LORA_IRQ, RADIOLIB_NC, LORA_BUSY);

NessoDisplay display;
int packetsReceived = 0;
int crcErrors = 0;

// Redraw the status screen (240x135 landscape)
void showStatus(const char *status, uint16_t color, const String &line1, const String &line2) {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(3);
  display.drawString("LoRa RX", 10, 8);
  display.setTextSize(2);
  display.drawString("915 MHz SF7", 10, 42);
  display.setTextColor(color);
  display.drawString(status, 10, 66);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(1);
  display.drawString(line1, 10, 92);
  display.setTextColor(TFT_LIGHTGREY);
  display.drawString(line2, 10, 112);
}

void showListening() {
  showStatus("Listening...", TFT_YELLOW,
             "Packets: " + String(packetsReceived) + "  CRC err: " + String(crcErrors), "");
}

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  showStatus("Starting...", TFT_YELLOW, "", "");

  // Enable the SX1262 module
  pinMode(LORA_ENABLE, OUTPUT);
  digitalWrite(LORA_ENABLE, HIGH);

  // Enable the LNA (required for receiving - antenna signal won't pass through if LOW)
  pinMode(LORA_LNA_ENABLE, OUTPUT);
  digitalWrite(LORA_LNA_ENABLE, HIGH);

  // Enable the RF antenna switch power
  pinMode(LORA_ANTENNA_SWITCH, OUTPUT);
  digitalWrite(LORA_ANTENNA_SWITCH, HIGH);

  // Initialize the LoRa® module
  Serial.print(F("[SX1262] Initializing... "));
  ConfigLoRa_t config;
  config.frequency = LORA_FREQUENCY;
  config.bandwidth = RADIOLIB_UNIT_KILO(125);
  config.spreadingFactor = 7;
  config.codingRate = 5;
  config.syncWord = RADIOLIB_LORA_SYNC_WORD_PRIVATE;
  config.power = 10;
  config.preambleLength = 8;
  int state = radio.begin(config);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.print(F("failed, code "));
    Serial.println(state);
    showStatus("Radio FAIL", TFT_RED, "code " + String(state), "");
    while (true);
  }
  Serial.println(F("success!"));
  showListening();

  // Tell the SX1262 to use its DIO2 pin to control the antenna Rx/Tx switch
  radio.setDio2AsRfSwitch(true);
}

void loop() {
  // Create a string to store the received message.
  String str;
  
  // Try to receive a packet.
  int state = radio.receive(str);

  if (state == RADIOLIB_ERR_NONE) {
    // Packet was received successfully.
    Serial.print(F("\n[SX1262] Received packet: "));
    Serial.println(str);

    // Print packet statistics.
    Serial.print(F("[SX1262] RSSI: "));
    Serial.print(radio.getRSSI());
    Serial.print(F(" dBm, SNR: "));
    Serial.print(radio.getSNR());
    Serial.println(F(" dB"));

    packetsReceived++;
    showStatus("Received", TFT_GREEN, str,
               "#" + String(packetsReceived) + "  RSSI " + String(radio.getRSSI(), 0) +
               " dBm  SNR " + String(radio.getSNR(), 1) + " dB");

  } else if (state == RADIOLIB_ERR_CRC_MISMATCH) {
    Serial.println(F("[SX1262] CRC error!"));
    crcErrors++;
    showListening();
  } else if (state != RADIOLIB_ERR_RX_TIMEOUT) {
    // Some other error occurred. Timeout is expected and ignored.
    Serial.print(F("[SX1262] Failed, code "));
    Serial.println(state);
  }
}