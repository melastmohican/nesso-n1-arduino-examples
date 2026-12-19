// Port of Waveshare QMI8658_Advanced to the Nesso N1 (BMI270 via the Nesso library's IMU object).
// Features: offset calibration, low-pass filter, roll/pitch/yaw, motion detection.
// Shown on screen as a tilt bubble plus numbers, and on Serial.
//   KEY1 or "cal" on Serial = recalibrate (keep the Nesso still and flat).
// Differences from the QMI8658 original: the BMI270 API reports accel in g (converted here to m/s^2)
// and has no temperature reading, so that column is gone.
#include <Arduino_Nesso_N1.h>
#include <math.h>

NessoDisplay display;
LGFX_Sprite canvas(&display);  // off-screen frame, pushed once per update (no flicker)

static const float G = 9.80665f;

// Motion detection
float accelThreshold = 2.0;  // m/s^2 away from 1 g
float gyroThreshold = 10.0;  // deg/s
bool motionDetected = false;
unsigned long lastMotionTime = 0;

// Calibration offsets (m/s^2, deg/s)
float aOff[3] = {0, 0, 0};
float gOff[3] = {0, 0, 0};

// Low-pass filter state
float fA[3] = {0, 0, 0};
float fG[3] = {0, 0, 0};
const float alpha = 0.1;  // 0..1, lower = more filtering

float roll = 0, pitch = 0, yaw = 0;
float accelMag = G, gyroMag = 0;

bool readSample(float a[3], float g[3]) {
  if (!IMU.accelerationAvailable() || !IMU.gyroscopeAvailable()) return false;
  IMU.readAcceleration(a[0], a[1], a[2]);
  IMU.readGyroscope(g[0], g[1], g[2]);
  for (int i = 0; i < 3; i++) a[i] *= G;  // g -> m/s^2
  return true;
}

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

// Averages 3 s of samples. If the board moved (gyro spread too high), says so and retries.
// The BMI270 runs at ~25 Hz here, so 3 s is ~75 samples.
void performCalibration() {
  Serial.println("\nCalibration: keep the Nesso still and flat. Starting in 3 s...");
  for (int i = 3; i > 0; i--) {
    char b[24];
    snprintf(b, sizeof(b), "Starting in %d", i);
    drawMessage("Calibrating", b);
    Serial.print(i);
    Serial.println("...");
    delay(1000);
  }

  for (int attempt = 1; attempt <= 5; attempt++) {
    drawMessage("Calibrating", "Keep still and flat...");
    float sa[3] = {0, 0, 0}, sg[3] = {0, 0, 0}, sg2[3] = {0, 0, 0};
    int n = 0;
    unsigned long start = millis();
    while (millis() - start < 3000) {
      float a[3], g[3];
      if (readSample(a, g)) {
        for (int i = 0; i < 3; i++) { sa[i] += a[i]; sg[i] += g[i]; sg2[i] += g[i] * g[i]; }
        n++;
      }
      delay(2);
    }
    if (n < 10) {
      Serial.println("Calibration failed: too few samples.");
      return;
    }

    // Gyro spread (std dev, deg/s) must be small if the board sat still
    float spread = 0;
    for (int i = 0; i < 3; i++) {
      float m = sg[i] / n;
      float var = sg2[i] / n - m * m;
      spread = max(spread, sqrtf(max(var, 0.0f)));
    }
    if (spread > 1.0f) {
      Serial.printf("Moved during calibration (spread %.2f dps), retry %d/5...\n", spread, attempt);
      drawMessage("It moved!", "Keep it still, retrying...");
      delay(1500);
      continue;
    }

    for (int i = 0; i < 3; i++) {
      aOff[i] = sa[i] / n;
      gOff[i] = sg[i] / n;
    }
    // Remove gravity from whichever axis carries it (works face up or face down)
    int up = 0;
    for (int i = 1; i < 3; i++) if (fabsf(aOff[i]) > fabsf(aOff[up])) up = i;
    aOff[up] -= (aOff[up] > 0 ? G : -G);

    for (int i = 0; i < 3; i++) { fA[i] = 0; fG[i] = 0; }
    yaw = 0;

    Serial.printf("Calibrated from %d samples (gyro spread %.2f dps)\n", n, spread);
    Serial.printf("Accel offsets: %.3f, %.3f, %.3f\n", aOff[0], aOff[1], aOff[2]);
    Serial.printf("Gyro offsets:  %.3f, %.3f, %.3f\n", gOff[0], gOff[1], gOff[2]);
    Serial.println("Type 'cal' or press KEY1 to recalibrate.");
    return;
  }
  Serial.println("Calibration gave up: the board never held still.");
}

void calculateOrientation(float ax, float ay, float az, float gz) {
  roll = atan2f(ay, sqrtf(ax * ax + az * az)) * 180.0f / M_PI;
  pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 180.0f / M_PI;

  // Yaw: gyro integration only, drifts over time (there is no magnetometer reference)
  static unsigned long lastTime = 0;
  unsigned long now = millis();
  if (lastTime > 0) yaw += gz * ((now - lastTime) / 1000.0f);
  lastTime = now;
  while (yaw > 180) yaw -= 360;
  while (yaw < -180) yaw += 360;
}

void checkMotion() {
  float dev = fabsf(accelMag - G);
  if (dev > accelThreshold || gyroMag > gyroThreshold) {
    if (!motionDetected) Serial.println("Motion detected!");
    motionDetected = true;
    lastMotionTime = millis();
  } else if (motionDetected && millis() - lastMotionTime > 2000) {
    Serial.println("Motion stopped.");
    motionDetected = false;
  }
}

void drawScreen() {
  canvas.fillSprite(TFT_BLACK);

  // Tilt bubble: dot moves with roll (x) and pitch (y); +-45 degrees reaches the edge
  const int cx = 67, cy = 67, R = 60;
  canvas.drawCircle(cx, cy, R, TFT_WHITE);
  canvas.drawCircle(cx, cy, R / 2, TFT_DARKGREY);
  canvas.drawFastHLine(cx - R, cy, 2 * R + 1, TFT_DARKGREY);
  canvas.drawFastVLine(cx, cy - R, 2 * R + 1, TFT_DARKGREY);
  float bx = constrain(roll / 45.0f, -1.0f, 1.0f);
  float by = constrain(pitch / 45.0f, -1.0f, 1.0f);
  float len = sqrtf(bx * bx + by * by);
  if (len > 1) { bx /= len; by /= len; }
  uint16_t dot = motionDetected ? TFT_RED : TFT_GREEN;
  canvas.fillCircle(cx + (int)(bx * (R - 6)), cy + (int)(by * (R - 6)), 6, dot);

  // Numbers
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_CYAN, TFT_BLACK);
  canvas.setCursor(140, 8);
  canvas.printf("Roll  %6.1f", roll);
  canvas.setCursor(140, 22);
  canvas.printf("Pitch %6.1f", pitch);
  canvas.setCursor(140, 36);
  canvas.printf("Yaw   %6.1f", yaw);
  canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
  canvas.setCursor(140, 56);
  canvas.printf("|a| %5.2f m/s2", accelMag);
  canvas.setCursor(140, 70);
  canvas.printf("|g| %5.1f dps", gyroMag);

  canvas.setTextSize(2);
  canvas.setTextColor(motionDetected ? TFT_RED : TFT_GREEN, TFT_BLACK);
  canvas.setCursor(140, 92);
  canvas.print(motionDetected ? "MOTION" : "STILL");
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
  canvas.setCursor(140, 122);
  canvas.print("KEY1 = recalibrate");

  canvas.pushSprite(0, 0);
}

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  canvas.setColorDepth(16);
  canvas.createSprite(240, 135);

  Serial.println("BMI270 Advanced (Nesso N1)");
  if (!IMU.begin()) {
    Serial.println("Failed to initialize IMU!");
    drawMessage("IMU init failed", "Check the board");
    while (1) delay(1000);
  }
  Serial.print("Accel rate: ");
  Serial.print(IMU.accelerationSampleRate());
  Serial.print(" Hz, gyro rate: ");
  Serial.print(IMU.gyroscopeSampleRate());
  Serial.println(" Hz");

  performCalibration();
  Serial.println("Time(ms)\tMotion\tRoll\tPitch\tYaw\tAccel_Mag\tGyro_Mag");
}

void loop() {
  static unsigned long lastDraw = 0, lastPrint = 0;
  float a[3], g[3];

  if (readSample(a, g)) {
    for (int i = 0; i < 3; i++) {
      a[i] -= aOff[i];
      g[i] -= gOff[i];
      fA[i] = alpha * a[i] + (1 - alpha) * fA[i];
      fG[i] = alpha * g[i] + (1 - alpha) * fG[i];
    }
    calculateOrientation(fA[0], fA[1], fA[2], fG[2]);
    accelMag = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    gyroMag = sqrtf(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);
    checkMotion();
  }

  unsigned long now = millis();
  if (now - lastPrint >= 50) {
    lastPrint = now;
    Serial.printf("%lu\t%s\t%.1f\t%.1f\t%.1f\t%.2f\t%.2f\n", now, motionDetected ? "YES" : "NO",
                  roll, pitch, yaw, accelMag, gyroMag);
  }
  if (now - lastDraw >= 100) {
    lastDraw = now;
    drawScreen();
  }

  bool cal = false;
  if (Serial.available()) {
    String cmd = Serial.readString();
    cmd.trim();
    cal = (cmd == "cal" || cmd == "calibrate");
  }
  if (digitalRead(KEY1) == LOW) {
    while (digitalRead(KEY1) == LOW) delay(10);  // wait for release
    cal = true;
  }
  if (cal) performCalibration();
  delay(2);
}
