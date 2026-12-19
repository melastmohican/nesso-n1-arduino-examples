// Arduino Nesso N1 BLE Blinky (Nordic LED Button Service)
// Port of XIAO nRF54LM20A nrf_blinky to the esp32 core 4.x BLE.h API.
//   Service  00001523-1212-efde-1523-785feabcd123
//   Button   00001524-...  read + notify   (KEY1 on the Nesso: 1 = pressed)
//   LED      00001525-...  read + write    (1 = LED on)
// Use the "nRF Blinky" app or "nRF Connect" to control the LED and see the button.
// The LED turns on while a central is connected, as in the XIAO version.

#include <Arduino_Nesso_N1.h>
#include <BLE.h>

static const BLEUUID LBS_SERVICE("00001523-1212-efde-1523-785feabcd123");
static const BLEUUID LBS_BUTTON("00001524-1212-efde-1523-785feabcd123");
static const BLEUUID LBS_LED("00001525-1212-efde-1523-785feabcd123");

NessoDisplay display;
BLECharacteristic buttonChr;
BLECharacteristic ledChr;

static uint8_t g_button = 0;
static uint8_t g_led = 0;
static volatile bool g_connected = false;
static volatile bool g_dirty = true;

void setLed(bool on) {
  g_led = on ? 1 : 0;
  digitalWrite(LED_BUILTIN, on ? LOW : HIGH);  // inverted logic
  g_dirty = true;
}

void drawState() {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_WHITE);
  display.setTextSize(2);
  display.drawString("BLE Blinky", 10, 6);
  display.setTextSize(2);
  display.setTextColor(g_connected ? TFT_GREEN : TFT_YELLOW);
  display.drawString(g_connected ? "Connected" : "Advertising", 10, 34);
  display.setTextSize(3);
  display.setTextColor(g_led ? TFT_YELLOW : TFT_DARKGREY);
  display.drawString(g_led ? "LED: ON" : "LED: off", 10, 66);
  display.setTextSize(2);
  display.setTextColor(g_button ? TFT_CYAN : TFT_DARKGREY);
  display.drawString(g_button ? "KEY1: pressed" : "KEY1: released", 10, 106);
}

void onClientConnect(BLEServer server, const BLEConnInfo &conn) {
  Serial.printf("Client connected: %s\n", conn.getAddress().toString().c_str());
  g_connected = true;
  setLed(true);
  ledChr.setValue(&g_led, 1);
}

void onClientDisconnect(BLEServer server, const BLEConnInfo &conn, uint8_t reason) {
  Serial.printf("Client disconnected (reason 0x%02X)\n", reason);
  g_connected = false;
  setLed(false);
  ledChr.setValue(&g_led, 1);
  server.startAdvertising();
}

void setup() {
  Serial.begin(115200);
  display.begin();                 // also sets KEY1/KEY2 to INPUT_PULLUP and LED_BUILTIN to OUTPUT
  display.setRotation(1);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(KEY1, INPUT_PULLUP);
  setLed(false);
  g_button = (digitalRead(KEY1) == LOW) ? 1 : 0;

  BTStatus status = BLE.begin("Nesso Blinky");
  if (!status) {
    Serial.printf("BLE init failed: %s\n", status.toString());
    while (true) delay(1000);
  }

  BLEServer server = BLE.createServer();
  server.onConnect(onClientConnect);
  server.onDisconnect(onClientDisconnect);

  BLEService lbs = server.createService(LBS_SERVICE);

  buttonChr = lbs.createCharacteristic(LBS_BUTTON, BLEProperty::Read | BLEProperty::Notify, BLEPermission::ReadOpen);
  buttonChr.setValue(&g_button, 1);

  ledChr = lbs.createCharacteristic(LBS_LED, BLEProperty::Read | BLEProperty::Write, BLEPermission::ReadWriteOpen);
  ledChr.setValue(&g_led, 1);
  ledChr.onWrite([](BLECharacteristic c, const BLEConnInfo &conn) {
    size_t len = 0;
    const uint8_t *data = c.getValue(&len);
    if (len > 0) setLed(data[0] != 0);
    Serial.printf("LED write: %u\n", g_led);
  });

  status = server.start();
  if (!status) {
    Serial.printf("Server start failed: %s\n", status.toString());
    while (true) delay(1000);
  }

  BLEAdvertising adv = BLE.getAdvertising();
  adv.addServiceUUID(LBS_SERVICE);
  status = adv.start();
  if (!status) {
    Serial.printf("Advertising failed: %s\n", status.toString());
    while (true) delay(1000);
  }

  Serial.println("Nesso BLE Blinky ready. Connect with nRF Blinky / nRF Connect.");
}

void loop() {
  delay(10);

  uint8_t now = (digitalRead(KEY1) == LOW) ? 1 : 0;
  if (now != g_button) {
    g_button = now;
    buttonChr.setValue(&g_button, 1);
    if (buttonChr.getSubscribedCount() > 0) buttonChr.notify();
    g_dirty = true;
  }

  if (g_dirty) {
    g_dirty = false;
    drawState();
  }
}
