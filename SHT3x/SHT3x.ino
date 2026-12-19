/*
 * SHT3x for the Nesso N1: temperature and humidity from any SHT3x-compatible sensor
 * (Sensirion SHT30/SHT31, and clones such as the GXHT30C) on the Nesso's Grove port.
 *
 * Same output as Modulino ThermoBasic (C, F, rH on Serial and on the screen), but it talks to the sensor
 * directly with the SHT31 library instead of the Modulino library, so a chip at address 0x44 is not mistaken
 * for the older HS3003. The sensor is found at 0x44 or 0x45 on the Grove pins (SDA GPIO5 white, SCL GPIO4 yellow) or on Qwiic.
 */
#include <Arduino_Nesso_N1.h>
#include <Wire.h>
#include <SHT31.h>

NessoDisplay display;
LGFX_Sprite canvas(&display);

// ---- I2C bus detection -------------------------------------------------------------------------
// Where the sensor can be (from the Nesso N1 pinout):
//  * Qwiic connector = the MAIN I2C bus (SDA GPIO10, SCL GPIO8, 3.3 V). It is shared with the touch panel
//    (0x38), the IMU (0x68) and two I/O expanders (0x43 and 0x44). So a sensor on Qwiic can NOT use 0x44:
//    that address belongs to the expander. An SHT3x/GXHT30C must be set to its alternate address 0x45.
//  * Grove connector = GPIO 5 and 4 (5 V, needs GROVE_POWER_EN). Not an I2C bus by default, but any pair of
//    pins works, so as a fallback we re-pin Wire onto them (SDA GPIO5 = white wire, SCL GPIO4 = yellow wire, confirmed on hardware) and look at 0x44 and 0x45.
//    (The I/O expander lives on the main bus, so keys and expander pins are unusable while Wire is on Grove.)
struct BusCfg { int sda, scl; const char *name; };
static const BusCfg kGrove[] = {
  {5, 4, "Grove SDA5 SCL4"},
};
TwoWire *sensorWire = &Wire;
const char *busName = "none";
uint8_t sensorAddr = 0;

static bool ack(TwoWire &w, uint8_t addr) {
  w.beginTransmission(addr);
  return w.endTransmission() == 0;
}

static const char *knownName(uint8_t a) {
  switch (a) {
    case 0x38: return "touch panel";
    case 0x43: return "I/O expander E0";
    case 0x44: return "I/O expander E1";
    case 0x45: return "<-- sensor address";
    case 0x68: return "IMU BMI270";
    default: return "";
  }
}

static bool findSensor() {
  // 1. Qwiic = main bus. Print everything on it, then look for a sensor at 0x45.
  Serial.println("Main bus (Qwiic) devices:");
  for (uint8_t a = 1; a < 127; a++) {
    if (ack(Wire, a)) Serial.printf("  0x%02X %s\n", a, knownName(a));
  }
  if (ack(Wire, 0x45)) {
    busName = "Qwiic (main bus)";
    sensorAddr = 0x45;
    return true;
  }
  Serial.println("Nothing at 0x45 on Qwiic. (0x44 is the Nesso's own expander.)");

  // 2. Grove fallback
  Serial.println("Trying the Grove port ...");
  pinMode(GROVE_POWER_EN, OUTPUT);       // expander pin, on the main bus (Wire is still on 10/8 here)
  digitalWrite(GROVE_POWER_EN, HIGH);    // power the Grove port
  delay(300);
  for (const BusCfg &b : kGrove) {
    Wire.end();
    Wire.setPins(b.sda, b.scl);
    Wire.begin();
    Wire.setClock(100000);
    for (uint8_t addr : {0x44, 0x45}) {
      bool ok = ack(Wire, addr);
      Serial.printf("  %s 0x%02X %s\n", b.name, addr, ok ? "ACK" : "no answer");
      if (ok) {
        busName = b.name;
        sensorAddr = addr;
        return true;
      }
    }
  }
  Wire.end();
  Wire.setPins(10, 8);                   // put the main bus back
  Wire.begin();
  return false;
}

SHT31 *sht = nullptr;
bool ready = false;

// ---- Screen ------------------------------------------------------------------------------------
const int HIST = 120;               // temperature history, one sample per reading
float hist[HIST];
int histCount = 0;

static void pushHist(float c) {
  if (histCount < HIST) hist[histCount++] = c;
  else { memmove(hist, hist + 1, (HIST - 1) * sizeof(float)); hist[HIST - 1] = c; }
}

static void drawReading(const char *title, float c, float f, float rh) {
  canvas.fillSprite(TFT_BLACK);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_GREEN, TFT_BLACK);
  canvas.setCursor(4, 3);
  canvas.print(title);
  canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
  canvas.setCursor(4, 14);
  canvas.printf("0x%02X  %s", sensorAddr, busName);

  // Temperature: big number, then C and F placed after the number's real width
  char tbuf[12];
  snprintf(tbuf, sizeof(tbuf), "%.1f", c);
  int ux = 4 + strlen(tbuf) * 24 + 6;   // size-4 text is 24 px per character
  canvas.setTextColor(TFT_ORANGE, TFT_BLACK);
  canvas.setTextSize(4);
  canvas.setCursor(4, 30);
  canvas.print(tbuf);
  canvas.setTextSize(2);
  canvas.setCursor(ux, 30);
  canvas.print("C");
  canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
  canvas.setCursor(ux, 48);
  canvas.printf("%.1fF", f);

  // Humidity
  canvas.setTextColor(TFT_CYAN, TFT_BLACK);
  canvas.setTextSize(2);
  canvas.setCursor(4, 68);
  canvas.printf("%.1f %%rH", rh);
  canvas.drawRect(150, 70, 86, 12, TFT_WHITE);
  canvas.fillRect(151, 71, (int)(84 * constrain(rh, 0, 100) / 100.0f), 10, TFT_CYAN);

  // History graph (autoscaled), bottom strip
  const int gx = 4, gy = 92, gw = 232, gh = 38;
  canvas.drawRect(gx - 1, gy - 1, gw + 2, gh + 2, TFT_DARKGREY);
  if (histCount > 1) {
    float lo = hist[0], hi = hist[0];
    for (int i = 1; i < histCount; i++) { lo = min(lo, hist[i]); hi = max(hi, hist[i]); }
    if (hi - lo < 1.0f) { float m = (hi + lo) / 2; lo = m - 0.5f; hi = m + 0.5f; }
    for (int i = 1; i < histCount; i++) {
      int x0 = gx + (i - 1) * gw / (HIST - 1), x1 = gx + i * gw / (HIST - 1);
      int y0 = gy + gh - (int)((hist[i - 1] - lo) / (hi - lo) * gh);
      int y1 = gy + gh - (int)((hist[i] - lo) / (hi - lo) * gh);
      canvas.drawLine(x0, y0, x1, y1, TFT_ORANGE);
    }
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
    canvas.setCursor(gx + 2, gy + 2);
    canvas.printf("%.1f", hi);
    canvas.setCursor(gx + 2, gy + gh - 9);
    canvas.printf("%.1f", lo);
  }
  canvas.pushSprite(0, 0);
}

static void drawMessage(const char *l1, const char *l2, const char *l3 = "", const char *l4 = "") {
  canvas.fillSprite(TFT_BLACK);
  canvas.setTextSize(2);
  canvas.setTextColor(TFT_RED, TFT_BLACK);
  canvas.setCursor(6, 8);
  canvas.print(l1);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_WHITE, TFT_BLACK);
  canvas.setCursor(6, 40);  canvas.print(l2);
  canvas.setCursor(6, 56);  canvas.print(l3);
  canvas.setCursor(6, 72);  canvas.print(l4);
  canvas.pushSprite(0, 0);
}

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  canvas.setColorDepth(16);
  canvas.createSprite(240, 135);

  Serial.println("SHT3x (Nesso N1)");
  drawMessage("Searching...", "Qwiic port first (0x45), then Grove");

  if (!findSensor()) {
    Serial.println("No sensor found on Qwiic (0x45) or the Grove port.");
    drawMessage("No sensor found", "Qwiic: nothing at 0x45 (0x44 is the", "Nesso's own I/O expander). Grove: no", "answer either. GXHT30C: set ADDR = 0x45.");
    return;
  }
  Serial.printf("Sensor answers at 0x%02X on %s\n", sensorAddr, busName);

  sht = new SHT31(sensorAddr, sensorWire);
  ready = sht->begin();
  if (!ready) {
    Serial.println("SHT31 library could not start the sensor.");
    drawMessage("Sensor start failed", "It answers on the bus, but the SHT3x", "driver could not start it.");
    return;
  }
  Serial.printf("SHT3x status register: 0x%04X\n", sht->readStatus());
}

void loop() {
  if (!ready) { delay(1000); return; }

  if (!sht->read()) {
    Serial.printf("Read failed, error 0x%02X\n", sht->getError());
    drawMessage("Read failed", "The sensor stopped answering.", "Check the cable.");
    delay(1000);
    return;
  }
  float celsius = sht->getTemperature();
  float fahrenheit = (celsius * 9 / 5) + 32;
  float humidity = sht->getHumidity();

  Serial.print("Temperature (C) is: ");
  Serial.println(celsius);
  Serial.print("Temperature (F) is: ");
  Serial.println(fahrenheit);
  Serial.print("Humidity (rH) is: ");
  Serial.println(humidity);

  pushHist(celsius);
  drawReading("SHT3x (GXHT30C)", celsius, fahrenheit, humidity);
  delay(1000);
}
