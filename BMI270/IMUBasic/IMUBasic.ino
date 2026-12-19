// Port of Waveshare QMI8658_Basic to the Nesso N1 (BMI270 via the Nesso library's IMU object).
// Same idea as the original: pick units and decimal precision, print accel + gyro.
//   KEY1       toggle accelerometer unit  mg <-> m/s^2
//   KEY2       toggle gyroscope unit      dps <-> rad/s
//   Serial 'p' cycle precision 2 -> 4 -> 6 digits
// The BMI270 API delivers g and deg/s; the unit and precision layer is done here.
// No temperature column: the BMI270 API has none.
#include <Arduino_Nesso_N1.h>

NessoDisplay display;
LGFX_Sprite canvas(&display);

static const float G = 9.80665f;
static const float DEG2RAD = 0.017453292f;

bool accelMg = true;   // true = mg, false = m/s^2
bool gyroDps = true;   // true = dps, false = rad/s
int precision = 4;     // decimal places

float ax, ay, az, gx, gy, gz;  // latest values, in g and deg/s

// Convert a raw reading to the selected unit
float accelOut(float g) { return accelMg ? g * 1000.0f : g * G; }
float gyroOut(float dps) { return gyroDps ? dps : dps * DEG2RAD; }
const char *accelUnit() { return accelMg ? "mg" : "m/s2"; }
const char *gyroUnit() { return gyroDps ? "dps" : "rad/s"; }

void printHeader() {
  Serial.printf("\nTime(ms)\tAcc_X(%s)\tAcc_Y(%s)\tAcc_Z(%s)\tGyro_X(%s)\tGyro_Y(%s)\tGyro_Z(%s)\n",
                accelUnit(), accelUnit(), accelUnit(), gyroUnit(), gyroUnit(), gyroUnit());
}

void drawScreen() {
  canvas.fillSprite(TFT_BLACK);
  canvas.setTextSize(1);

  canvas.setTextColor(TFT_GREEN, TFT_BLACK);
  canvas.setCursor(4, 4);
  canvas.printf("BMI270   %d digits", precision);

  const char *axis[3] = {"X", "Y", "Z"};
  float a[3] = {ax, ay, az}, g[3] = {gx, gy, gz};

  canvas.setTextColor(TFT_CYAN, TFT_BLACK);
  canvas.setCursor(4, 22);
  canvas.printf("Accel (%s)", accelUnit());
  canvas.setCursor(124, 22);
  canvas.printf("Gyro (%s)", gyroUnit());

  canvas.setTextSize(2);
  for (int i = 0; i < 3; i++) {
    int y = 40 + i * 24;
    canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
    canvas.setCursor(4, y);
    canvas.printf("%s", axis[i]);
    canvas.setTextColor(TFT_WHITE, TFT_BLACK);
    canvas.setCursor(22, y);
    canvas.printf("%.*f", min(precision, 2), accelOut(a[i]));
    canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
    canvas.setCursor(124, y);
    canvas.printf("%s", axis[i]);
    canvas.setTextColor(TFT_WHITE, TFT_BLACK);
    canvas.setCursor(142, y);
    canvas.printf("%.*f", min(precision, 2), gyroOut(g[i]));
  }

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
  canvas.setCursor(4, 122);
  canvas.print("KEY1 accel unit   KEY2 gyro unit");
  canvas.pushSprite(0, 0);
}

bool pressed(auto pin) {
  if (digitalRead(pin) != LOW) return false;
  delay(20);
  while (digitalRead(pin) == LOW) delay(10);  // wait for release
  return true;
}

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  canvas.setColorDepth(16);
  canvas.createSprite(240, 135);

  Serial.println("BMI270 Basic (Nesso N1): flexible units and precision");
  if (!IMU.begin()) {
    Serial.println("Failed to initialize IMU!");
    while (1) delay(1000);
  }
  Serial.printf("Accel rate %.2f Hz, gyro rate %.2f Hz\n", IMU.accelerationSampleRate(), IMU.gyroscopeSampleRate());
  Serial.println("KEY1 = accel unit, KEY2 = gyro unit, send 'p' = precision");
  printHeader();
}

void loop() {
  static unsigned long lastPrint = 0, lastDraw = 0;

  if (IMU.accelerationAvailable()) IMU.readAcceleration(ax, ay, az);
  if (IMU.gyroscopeAvailable()) IMU.readGyroscope(gx, gy, gz);

  unsigned long now = millis();
  if (now - lastPrint >= 200) {
    lastPrint = now;
    Serial.printf("%lu\t%.*f\t%.*f\t%.*f\t%.*f\t%.*f\t%.*f\n", now,
                  precision, accelOut(ax), precision, accelOut(ay), precision, accelOut(az),
                  precision, gyroOut(gx), precision, gyroOut(gy), precision, gyroOut(gz));
  }
  if (now - lastDraw >= 100) {
    lastDraw = now;
    drawScreen();
  }

  if (pressed(KEY1)) { accelMg = !accelMg; printHeader(); }
  if (pressed(KEY2)) { gyroDps = !gyroDps; printHeader(); }
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'p') {
      precision = (precision == 2) ? 4 : (precision == 4) ? 6 : 2;
      Serial.printf("Precision: %d digits\n", precision);
    }
  }
  delay(5);
}
