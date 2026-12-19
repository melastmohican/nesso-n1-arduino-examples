/*
 * Modulino Thermo - Basic, for the Nesso N1
 * Port of Modulino/Thermo_Basic, with the readings also on the screen.
 *
 * Original: This example code is in the public domain.
 * Copyright (c) 2025 Arduino, SPDX-License-Identifier: MPL-2.0
 *
 * Why the stock sketch fails on a Nesso N1 (from the Nesso pinout):
 *  - The Qwiic connector is the Nesso's MAIN I2C bus (GPIO10/8), shared with the touch panel, the IMU and two
 *    I/O expanders at 0x43 and 0x44. The old Modulino Thermo (HS3003 at 0x44) collides with the expander at 0x44.
 *  - ModulinoThermo::begin() probes 0x44 first to tell the two Thermo versions apart (HS3003 at 0x44, SHT at 0x45).
 *    On a Nesso that probe is always answered by the expander, so it picks the HS3003 driver, even when the
 *    newer SHT-based Thermo at 0x45 is plugged in, and fails.
 *  - Reported upstream: https://github.com/arduino-libraries/Arduino_Modulino/issues/90
 *
 * What this port does: for the SHT-based Thermo at 0x45 (Qwiic) it gives the Modulino object its SHT31 driver
 * directly, then uses the normal getTemperature()/getHumidity() calls. That needs access to the class' private
 * members, hence the "#define private public" around the include. For a plain SHT3x (Grove or other) see ../../SHT3x.
 */
#include <Arduino_Nesso_N1.h>
#include <Wire.h>
#include <SHT31.h>
#define private public      // let the sketch set ModulinoThermo's private sensor (see the note above)
#define protected public
#include <Modulino.h>
#undef private
#undef protected

NessoDisplay display;
LGFX_Sprite canvas(&display);

// ---- Sensor detection --------------------------------------------------------------------------
// The Qwiic connector is the MAIN I2C bus (SDA GPIO10, SCL GPIO8, 3.3 V), shared with the touch panel (0x38),
// the IMU (0x68) and two I/O expanders (0x43, 0x44). The SHT-based Modulino Thermo answers at 0x45.
const uint8_t SENSOR_ADDR = 0x45;

static bool ack(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

static const char *knownName(uint8_t a) {
  switch (a) {
    case 0x38: return "touch panel";
    case 0x43: return "I/O expander E0";
    case 0x44: return "I/O expander E1";
    case SENSOR_ADDR: return "<-- Modulino Thermo";
    case 0x68: return "IMU BMI270";
    default: return "";
  }
}

static bool findSensor() {
  Serial.println("Qwiic (main bus) devices:");
  for (uint8_t a = 1; a < 127; a++) {
    if (ack(a)) Serial.printf("  0x%02X %s\n", a, knownName(a));
  }
  return ack(SENSOR_ADDR);
}

// Create object instance
ModulinoThermo thermo;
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
  canvas.printf("0x%02X  Qwiic", SENSOR_ADDR);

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

  Serial.println("Modulino Thermo - Basic (Nesso N1)");

  Wire.begin(10, 8);                    // Qwiic = main bus
  if (!findSensor()) {
    Serial.println("No Modulino Thermo at 0x45 on Qwiic.");
    drawMessage("No Thermo found", "Nothing answers at 0x45 on Qwiic.", "(0x44 is the Nesso's own I/O expander,", "so an old HS3003 Thermo cannot work.)");
    return;
  }

  // Initialize Modulino I2C communication
  Modulino.begin(Wire);

  // The library's own 0x44 probe is fooled by the I/O expander, so hand it the SHT31 driver directly.
  thermo._sensor_sht31 = new SHT31(SENSOR_ADDR, &Wire);
  thermo.initialized = thermo._sensor_sht31->begin();
  ready = thermo.initialized;
  if (!ready) {
    Serial.println("SHT31 driver could not start the sensor.");
    drawMessage("Sensor init failed", "Something answers at 0x45 but the", "SHT31 driver cannot start it.");
  }
}

void loop() {
  if (!ready) { delay(1000); return; }

  // Read temperature in Celsius from the sensor
  float celsius = thermo.getTemperature();

  // Convert Celsius to Fahrenheit
  float fahrenheit = (celsius * 9 / 5) + 32;

  // Read humidity percentage from the sensor
  float humidity = thermo.getHumidity();

  Serial.print("Temperature (C) is: ");
  Serial.println(celsius);

  Serial.print("Temperature (F) is: ");
  Serial.println(fahrenheit);

  Serial.print("Humidity (rH) is: ");
  Serial.println(humidity);

  pushHist(celsius);
  drawReading("Modulino Thermo", celsius, fahrenheit, humidity);
  delay(1000);
}
