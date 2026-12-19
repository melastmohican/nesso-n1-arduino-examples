// Port of Waveshare Calibrated_sensor_output to the Nesso N1 (BMI270 via the Nesso library's IMU object).
// The original uses FastIMU, which has no BMI270 support, so the calibration is done here:
// average 3 s of a still, flat board, then subtract the bias (gravity is left on the vertical axis,
// so a flat board reads 0, 0, 1 g).
// Output: tab-separated accel (g) and gyro (deg/s) on Serial, ready for the Arduino Serial Plotter,
// and a scrolling 6-trace plot on screen (accel top, gyro bottom).
//   KEY1 or "cal" on Serial = recalibrate.
#include <Arduino_Nesso_N1.h>
#include <math.h>

NessoDisplay display;
LGFX_Sprite canvas(&display);

// Calibration biases
float accelBias[3] = {0, 0, 0};  // g
float gyroBias[3] = {0, 0, 0};   // deg/s

// Scrolling plot history: one column per sample, newest on the right
const int W = 240, HALF = 62;  // each plot is 62 px tall
int16_t hist[6][W];            // pre-scaled pixel offsets from each plot's centre line
float ax, ay, az, gx, gy, gz;  // latest calibrated values
const float ACCEL_RANGE = 2.0f;    // plot is +-2 g
const float GYRO_RANGE = 250.0f;   // plot is +-250 deg/s
const uint16_t colors[3] = {TFT_RED, TFT_GREEN, TFT_CYAN};

void drawMessage(const char *l1, const char *l2) {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_WHITE, TFT_BLACK);
  display.setTextSize(2);
  display.setCursor(10, 35);
  display.print(l1);
  display.setTextSize(1);
  display.setTextColor(TFT_GREEN, TFT_BLACK);
  display.setCursor(10, 75);
  display.print(l2);
}

bool readRaw(float a[3], float g[3]) {
  if (!IMU.accelerationAvailable() || !IMU.gyroscopeAvailable()) return false;
  IMU.readAcceleration(a[0], a[1], a[2]);
  IMU.readGyroscope(g[0], g[1], g[2]);
  return true;
}

// 3 s average of a still board; retries if the gyro spread shows it moved (~25 Hz, ~75 samples)
void calibrate() {
  Serial.println("\nKeep the IMU still and level. Starting in 3 s...");
  for (int i = 3; i > 0; i--) {
    char b[24];
    snprintf(b, sizeof(b), "Starting in %d", i);
    drawMessage("Keep IMU level", b);
    Serial.print(i);
    Serial.println("...");
    delay(1000);
  }
  for (int attempt = 1; attempt <= 5; attempt++) {
    drawMessage("Calibrating", "Keep still and level...");
    float sa[3] = {0}, sg[3] = {0}, sg2[3] = {0};
    int n = 0;
    unsigned long start = millis();
    while (millis() - start < 3000) {
      float a[3], g[3];
      if (readRaw(a, g)) {
        for (int i = 0; i < 3; i++) { sa[i] += a[i]; sg[i] += g[i]; sg2[i] += g[i] * g[i]; }
        n++;
      }
      delay(2);
    }
    if (n < 10) { Serial.println("Calibration failed: too few samples."); return; }

    float spread = 0;
    for (int i = 0; i < 3; i++) {
      float m = sg[i] / n;
      spread = max(spread, sqrtf(max(sg2[i] / n - m * m, 0.0f)));
    }
    if (spread > 1.0f) {
      Serial.printf("Moved during calibration (spread %.2f dps), retry %d/5...\n", spread, attempt);
      drawMessage("It moved!", "Keep it still, retrying...");
      delay(1500);
      continue;
    }

    for (int i = 0; i < 3; i++) {
      accelBias[i] = sa[i] / n;
      gyroBias[i] = sg[i] / n;
    }
    // Gravity stays on the vertical axis: remove 1 g from whichever axis carries it
    int up = 0;
    for (int i = 1; i < 3; i++) if (fabsf(accelBias[i]) > fabsf(accelBias[up])) up = i;
    accelBias[up] -= (accelBias[up] > 0 ? 1.0f : -1.0f);

    Serial.println("Calibration done!");
    Serial.printf("Accel biases X/Y/Z (g):  %.4f, %.4f, %.4f\n", accelBias[0], accelBias[1], accelBias[2]);
    Serial.printf("Gyro biases X/Y/Z (dps): %.4f, %.4f, %.4f\n", gyroBias[0], gyroBias[1], gyroBias[2]);
    Serial.println("Type 'cal' or press KEY1 to recalibrate.");
    Serial.println("aX\taY\taZ\tgX\tgY\tgZ");
    for (int s = 0; s < 6; s++) for (int x = 0; x < W; x++) hist[s][x] = 0;
    return;
  }
  Serial.println("Calibration gave up: the board never held still.");
}

void pushHistory() {
  float v[6] = {ax, ay, az, gx, gy, gz};
  for (int s = 0; s < 6; s++) {
    memmove(&hist[s][0], &hist[s][1], (W - 1) * sizeof(int16_t));
    float range = (s < 3) ? ACCEL_RANGE : GYRO_RANGE;
    float px = constrain(v[s] / range, -1.0f, 1.0f) * (HALF / 2 - 1);
    hist[s][W - 1] = (int16_t)px;
  }
}

void drawScreen() {
  canvas.fillSprite(TFT_BLACK);
  const int cyA = HALF / 2, cyG = HALF + 5 + HALF / 2;  // centre lines of the two plots
  canvas.drawFastHLine(0, cyA, W, TFT_DARKGREY);
  canvas.drawFastHLine(0, cyG, W, TFT_DARKGREY);
  canvas.drawFastHLine(0, HALF + 2, W, TFT_WHITE);

  for (int s = 0; s < 6; s++) {
    int cy = (s < 3) ? cyA : cyG;
    uint16_t c = colors[s % 3];
    for (int x = 1; x < W; x++) canvas.drawLine(x - 1, cy - hist[s][x - 1], x, cy - hist[s][x], c);
  }

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
  canvas.setCursor(2, 2);
  canvas.print("Accel +-2g");
  canvas.setCursor(2, HALF + 7);
  canvas.print("Gyro +-250dps");
  canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
  canvas.setCursor(2, 127);
  canvas.print("X red  Y green  Z cyan    KEY1 = recal");
  canvas.pushSprite(0, 0);
}

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  canvas.setColorDepth(16);
  canvas.createSprite(W, 135);

  Serial.println("BMI270 calibrated sensor output (Nesso N1)");
  if (!IMU.begin()) {
    Serial.println("Error initializing IMU!");
    drawMessage("IMU init failed", "Check the board");
    while (1) delay(1000);
  }
  calibrate();
}

void loop() {
  static unsigned long lastDraw = 0;
  float a[3], g[3];

  if (readRaw(a, g)) {
    ax = a[0] - accelBias[0];
    ay = a[1] - accelBias[1];
    az = a[2] - accelBias[2];
    gx = g[0] - gyroBias[0];
    gy = g[1] - gyroBias[1];
    gz = g[2] - gyroBias[2];
    Serial.printf("%.3f\t%.3f\t%.3f\t%.2f\t%.2f\t%.2f\n", ax, ay, az, gx, gy, gz);
    pushHistory();
  }

  if (millis() - lastDraw >= 80) {
    lastDraw = millis();
    drawScreen();
  }

  bool cal = false;
  if (Serial.available()) {
    String cmd = Serial.readString();
    cmd.trim();
    cal = (cmd == "cal" || cmd == "calibrate");
  }
  if (digitalRead(KEY1) == LOW) {
    while (digitalRead(KEY1) == LOW) delay(10);
    cal = true;
  }
  if (cal) calibrate();
  delay(2);
}
