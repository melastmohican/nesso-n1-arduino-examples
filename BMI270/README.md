# BMI270: IMU sketches for the Nesso N1

Accelerometer and gyroscope sketches for the Arduino Nesso N1 (BMI270). `IMU` is the minimal original.
The other three are ports of the Waveshare ESP32-S3 Touch AMOLED 1.64" `QMI8658` examples, rewritten
for the BMI270 through the `IMU` object in the `Arduino_Nesso_N1` library. Board: `esp32:esp32:arduino_nesso_n1`
(core 4.0.0). All four were tested on the board.

## Sketches

| Sketch | Ported from | What it does |
|---|---|---|
| `IMU` | (original) | Prints accel (g) and gyro (deg/s) on Serial at 10 Hz |
| `IMUAdvanced` | `QMI8658_Advanced` | Calibration, low-pass filter, roll/pitch/yaw, motion detection. Screen shows a tilt bubble plus numbers |
| `IMUBasic` | `QMI8658_Basic` | Selectable units (mg or m/s², dps or rad/s) and precision. Screen shows both columns |
| `IMUCalibrated` | `Calibrated_sensor_output` | Calibrated accel and gyro on Serial (Serial Plotter format) plus a scrolling 6-trace plot on screen |

## Controls

| Sketch | KEY1 | KEY2 | Serial |
|---|---|---|---|
| `IMUAdvanced` | recalibrate | | `cal` recalibrates |
| `IMUBasic` | accel unit: mg / m/s² | gyro unit: dps / rad/s | `p` cycles precision 2, 4, 6 digits |
| `IMUCalibrated` | recalibrate | | `cal` recalibrates |

## Calibration

`IMUAdvanced` and `IMUCalibrated` calibrate at startup and on demand:

1. Countdown of 3 s. Lay the Nesso flat and still.
2. Average 3 s of samples (about 75 at the sensor's rate).
3. If the gyro readings varied by more than 1 dps (the board moved), the screen says "It moved!" and it retries, up to 5 times.
4. The biases are subtracted from every later reading. Gravity is removed from whichever axis carries it, so it works face up or face down. `IMUCalibrated` keeps 1 g on that axis, so a flat board reads 0, 0, 1 g.

Typical result on the test board: accel bias about 0.02 g on X and -0.04 g on Y, gyro bias up to 0.9 dps. After calibration the board at rest reads under 0.001 g off and under 0.05 dps.

## What is different from the QMI8658 originals

- **Units:** the BMI270 API returns acceleration in g and rotation in deg/s. The sketches convert to mg, m/s² or rad/s themselves.
- **Sample rate:** the Nesso library hard-codes both sensors to 25 Hz (`BMI2_ACC_ODR_25HZ` and `BMI2_GYR_ODR_25HZ` in the `configure_sensor()` of its `MyBoschSensor` class, `Arduino_Nesso_N1.h`), so `IMU.accelerationSampleRate()` reports 24.96. The original ran at 1000 Hz. A faster rate would mean subclassing that class and overriding `configure_sensor()`, or using the SparkFun BMI270 library that is also installed; neither was tried.
- **No temperature:** the BMI270 API used here has no temperature reading, so that column is gone.
- **No magnetometer:** the original's figure-8 magnetometer calibration is gone. Whether the Nesso has a magnetometer was not checked; it would not be reachable through this IMU object.
- **Yaw drifts:** yaw in `IMUAdvanced` is integrated from the gyro with no reference, so it drifts over time (the original does the same).
- **Calibration is our own:** the original `Calibrated_sensor_output` used FastIMU, which has no BMI270 support.

## Not ported

- `QMI8658_GetDataExample`: built on the QMI8658-specific SensorLib (FIFO, tap detection, pedometer).
- `IMUIdentifier`: an I2C WHO_AM_I scanner for 47 chips; on the Nesso it would only ever find the BMI270. `../I2C_Scan` covers the bus.

## Notes

- Screens draw into an off-screen `LGFX_Sprite` (240x135) and push it once per update, so there is no flicker.
- The IMU is on I2C (SDA 10, SCL 8), handled by the Nesso library.
