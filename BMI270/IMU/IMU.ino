#include <Arduino_Nesso_N1.h>

void setup() {
  Serial.begin(115200);
  while (!Serial); // Wait for serial port to connect

  Serial.println("Initializing IMU...");
  if (!IMU.begin()) {
    Serial.println("Failed to initialize IMU!");
    while (1);
  }

  Serial.print("Accel Rate: ");
  Serial.print(IMU.accelerationSampleRate());
  Serial.println(" Hz");

  Serial.print("Gyro Rate: ");
  Serial.print(IMU.gyroscopeSampleRate());
  Serial.println(" Hz");

  Serial.println("X\tY\tZ\t\t| X\tY\tZ");
  Serial.println("Accel (g)\t\t| Gyro (°/s)");
}

void loop() {
  float ax, ay, az;
  float gx, gy, gz;

  if (IMU.accelerationAvailable() && IMU.gyroscopeAvailable()) {
    IMU.readAcceleration(ax, ay, az);
    IMU.readGyroscope(gx, gy, gz);

    Serial.print("aX:");
    Serial.print(ax, 2);
    Serial.print(" aY:");
    Serial.print(ay, 2);
    Serial.print(" aZ:");
    Serial.print(az, 2);
    Serial.print("\t gX:");
    Serial.print(gx, 2);
    Serial.print(" gY:");
    Serial.print(gy, 2);
    Serial.print(" gZ:");
    Serial.println(gz, 2);
  }

  delay(100);
}