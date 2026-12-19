/*
 * The Things Network (LoRaWAN) on the Nesso N1: telemetry up, LED down.
 *
 * Same idea as ArduinoIoTCloud/CloudLed, over LoRaWAN instead of Wi-Fi:
 *  - Uplink (port 1, every 5 min, or KEY1 = send now): 5 bytes
 *        [0] battery percent  [1..2] battery millivolts (big endian)  [3..4] uplink counter (big endian)
 *  - Downlink (port 1): first byte 1 = LED and bulb on, 0 = off.
 *    LoRaWAN class A devices only receive right after they send, so a downlink queued in the console arrives
 *    after the next uplink. Press KEY1 to send one straight away.
 *
 * Radio: SX1262 through RadioLib's LoRaWAN stack, region US915, sub-band 2 (TTN's plan for North America).
 * The session and nonces are saved to flash (NVS), so a reset resumes the session instead of re-joining.
 * KEY1 + KEY2 held while resetting erases the saved session and joins again.
 *
 * Setup: see ../README.md. Credentials go in arduino_secrets.h (not committed; copy the .example file).
 * Needs RadioLib 7.x or newer and the Arduino_Nesso_N1 library.
 */
#include <Arduino_Nesso_N1.h>
#include <RadioLib.h>
#include <Preferences.h>
#include "arduino_secrets.h"

// ---- Settings ---------------------------------------------------------------------------------------------
const LoRaWANBand_t *REGION = &US915;
const uint8_t SUB_BAND = 2;                          // TTN US915 uses sub-band 2 (channels 8 to 15)
const uint32_t UPLINK_INTERVAL_MS = 5UL * 60UL * 1000UL;
const uint32_t JOIN_RETRY_MS = 60UL * 1000UL;

// ---- Radio and node ---------------------------------------------------------------------------------------
SX1262 radio = new Module(LORA_CS, LORA_IRQ, RADIOLIB_NC, LORA_BUSY);
LoRaWANNode node(&radio, REGION, SUB_BAND);

uint64_t joinEUI = SECRET_JOIN_EUI;
uint64_t devEUI = SECRET_DEV_EUI;
uint8_t appKey[] = { SECRET_APP_KEY };
uint8_t nwkKey[] = { SECRET_NWK_KEY };

NessoDisplay display;
NessoBattery battery;
Preferences prefs;

// ---- State shown on screen --------------------------------------------------------------------------------
bool ledOn = false;
String status = "starting";
uint16_t uplinkCount = 0;
String lastDown = "none yet";
String lastRadio = "";
uint32_t lastUplinkMs = 0;

// ---- Persistence: RadioLib hands us opaque buffers, we keep them in NVS -----------------------------------
static void storeBuf(const char *key, uint8_t *buf, size_t len) { prefs.putBytes(key, buf, len); }
static void restoreBuf(const char *key, uint8_t *buf, size_t len) {
  if (prefs.getBytesLength(key) == len) prefs.getBytes(key, buf, len);
  else memset(buf, 0, len);                           // nothing saved yet: RadioLib treats an empty buffer as "no session"
}
static void storePersistence(uint8_t *b, size_t l) { storeBuf("persist", b, l); }
static void restorePersistence(uint8_t *b, size_t l) { restoreBuf("persist", b, l); }
static void storeSession(uint8_t *b, size_t l) { storeBuf("session", b, l); }
static void restoreSession(uint8_t *b, size_t l) { restoreBuf("session", b, l); }

// ---- Screen -----------------------------------------------------------------------------------------------
void drawBulb(int cx, int cy, bool on) {
  uint16_t glass = on ? TFT_YELLOW : TFT_LIGHTGREY;
  if (on) {
    for (int i = 0; i < 8; i++) {
      float a = i * PI / 4;
      display.drawLine(cx + cos(a) * 28, cy + sin(a) * 28, cx + cos(a) * 36, cy + sin(a) * 36, TFT_YELLOW);
    }
  }
  display.fillCircle(cx, cy, 21, glass);
  display.fillCircle(cx - 6, cy - 7, 5, TFT_WHITE);
  display.fillRect(cx - 9, cy + 15, 18, 9, glass);
  display.fillRect(cx - 9, cy + 25, 18, 5, TFT_DARKGREY);
  display.fillRect(cx - 9, cy + 32, 18, 5, TFT_DARKGREY);
}

void draw() {
  display.fillScreen(TFT_BLACK);
  display.setTextSize(1);
  display.setTextColor(TFT_CYAN, TFT_BLACK);
  display.drawString("TTN  US915 sb2", 4, 4);
  display.setTextColor(TFT_WHITE, TFT_BLACK);
  display.drawString(status, 4, 22);
  display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  display.drawString("Uplinks: " + String(uplinkCount), 4, 44);
  display.drawString("Batt: " + String(battery.getChargeLevel()) + "%  " + String(battery.getVoltage(), 2) + "V", 4, 58);
  display.drawString("Down: " + lastDown, 4, 72);
  display.drawString(lastRadio, 4, 86);
  display.setTextColor(TFT_DARKGREY, TFT_BLACK);
  display.drawString("KEY1: send now", 4, 118);
  drawBulb(190, 55, ledOn);
}

void setLed(bool on) {
  ledOn = on;
  digitalWrite(LED_BUILTIN, on ? LOW : HIGH);         // the Nesso LED is active low
}

// ---- Join and uplink ----------------------------------------------------------------------------------------
bool join() {
  status = "joining...";
  draw();
  int16_t state = node.beginOTAA(joinEUI, devEUI, nwkKey, appKey);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.printf("beginOTAA failed: %d\n", state);
    status = "keys error " + String(state);
    return false;
  }
  state = node.activateOTAA();
  if (state == RADIOLIB_LORAWAN_NEW_SESSION) {
    Serial.println("Joined (new session)");
    status = "joined";
    return true;
  }
  if (state == RADIOLIB_LORAWAN_SESSION_RESTORED) {
    Serial.println("Session restored from flash, no join needed");
    status = "session restored";
    return true;
  }
  Serial.printf("Join failed: %d (-1116 means no Join Accept was heard)\n", state);
  status = "join failed " + String(state);
  return false;
}

void sendUplink() {
  uint16_t pct = battery.getChargeLevel();
  uint16_t mv = (uint16_t)(battery.getVoltage() * 1000.0f);
  uplinkCount++;
  uint8_t up[5] = { (uint8_t)pct, (uint8_t)(mv >> 8), (uint8_t)mv, (uint8_t)(uplinkCount >> 8), (uint8_t)uplinkCount };

  uint8_t down[16];
  size_t downLen = sizeof(down);
  LoRaWANEvent_t evUp, evDown;
  status = "sending...";
  draw();
  int16_t state = node.sendReceive(up, sizeof(up), 1, down, &downLen, false, &evUp, &evDown);
  lastUplinkMs = millis();

  if (state < RADIOLIB_ERR_NONE) {
    Serial.printf("sendReceive error: %d\n", state);
    status = "uplink error " + String(state);
    return;
  }
  Serial.printf("Uplink #%u sent (batt %u%%, %u mV)\n", uplinkCount, pct, mv);
  status = "uplink #" + String(uplinkCount) + " ok";

  if (state > 0 && downLen > 0) {                    // 1 or 2: downlink in receive window 1 or 2
    lastRadio = "RSSI " + String(radio.getRSSI(), 0) + " SNR " + String(radio.getSNR(), 1);
    lastDown = "port " + String(evDown.fPort) + " byte " + String(down[0]);
    Serial.printf("Downlink on port %u, first byte %u (%s)\n", evDown.fPort, down[0], lastRadio.c_str());
    if (evDown.fPort == 1) setLed(down[0] != 0);
  } else {
    lastDown = "none this time";
  }
}

// ---- Arduino --------------------------------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(1500);
  display.begin();
  display.setRotation(1);
  pinMode(LED_BUILTIN, OUTPUT);
  setLed(false);
  battery.begin();
  battery.enableCharge();

  prefs.begin("lorawan", false);
  if (digitalRead(KEY1) == LOW && digitalRead(KEY2) == LOW) {   // erase the saved session
    prefs.clear();
    status = "session erased";
    Serial.println("Saved session erased");
    draw();
    delay(1500);
  }

  // Power up the radio path exactly as the raw LoRa sketches in ../../LoRa do
  pinMode(LORA_ENABLE, OUTPUT);
  digitalWrite(LORA_ENABLE, LOW);                    // reset pulse, as in the Arduino forum thread on Nesso LoRa range
  delay(10);
  digitalWrite(LORA_ENABLE, HIGH);
  delay(10);
  pinMode(LORA_LNA_ENABLE, OUTPUT);
  digitalWrite(LORA_LNA_ENABLE, HIGH);
  pinMode(LORA_ANTENNA_SWITCH, OUTPUT);
  digitalWrite(LORA_ANTENNA_SWITCH, HIGH);

  ConfigLoRa_t config;
  config.frequency = RADIOLIB_UNIT_MEGA(915);        // LoRaWAN picks the real channels itself
  int16_t state = radio.begin(config);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.printf("radio.begin() failed: %d\n", state);
    status = "radio fail " + String(state);
    draw();
    while (true) delay(1000);
  }
  radio.setDio2AsRfSwitch(true);

  node.setCallbackStorePersistence(storePersistence);
  node.setCallbackRestorePersistence(restorePersistence);
  node.setCallbackStoreSession(storeSession);
  node.setCallbackRestoreSession(restoreSession);

  while (!join()) {
    draw();
    delay(JOIN_RETRY_MS);
  }
  draw();
  sendUplink();                                       // first uplink straight away
  draw();
}

void loop() {
  bool now = false;
  if (digitalRead(KEY1) == LOW) {
    while (digitalRead(KEY1) == LOW) delay(10);
    now = true;
  }
  if (now || millis() - lastUplinkMs >= UPLINK_INTERVAL_MS) {
    sendUplink();
    draw();
  }
  delay(50);
}
