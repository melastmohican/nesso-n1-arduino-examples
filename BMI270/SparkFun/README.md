# SparkFun BMI270 library on the Nesso N1

Four examples from the **SparkFun BMI270 Arduino Library** (1.0.3, Library Manager), ported to the Nesso N1. It wraps Bosch's official BMI270 sensor API and exposes features the Nesso library's `IMU` object doesn't: on-chip motion detection, step counting and wrist gestures, with interrupts. Board: `esp32:esp32:arduino_nesso_n1` (core 4.0.0).

## Serial only, the screen stays blank

These sketches print on Serial at 115200 baud and don't use the display. They can't include `Arduino_Nesso_N1.h`: it pulls in `Arduino_BMI270_BMM150`, which bundles its own copy of Bosch's `bmi2.c`, and the SparkFun library bundles another. Using both fails at link time with "multiple definition" errors. Without the Nesso library nothing turns the backlight on, so the screen is dark.

## Changes from the originals

- `Wire.begin(SDA, SCL)`: the IMU is on the Nesso's main I2C bus (GPIO10 and GPIO8) at 0x68.
- Interrupt pin is `SYS_IRQ` (GPIO3), where the Nesso wires the IMU's INT1 line. It is shared with the touch interrupt, which these sketches don't use.

## Sketches

| Sketch | What it does | Checked on the board |
|---|---|---|
| `SparkFunBasicReadings` | Accel (g) and gyro (deg/s) at 50 Hz. The Nesso library's own reading rate is fixed at 25 Hz | Yes: flat board reads Z about 0.994 g |
| `SparkFunMotionDetection` | Interrupt on "any motion" and "no motion" | Yes: still board gives "No motion", shaking gives "Any motion" |
| `SparkFunStepCounter` | Step detector, step counter and activity (still, walking, running) | Yes: counted 34 steps, reported Walking and Running |
| `SparkFunWristGestures` | Wrist wake-up and wrist gestures, designed for a smartwatch | Partly: "Wake up!" and "Shake jiggle" confirmed. Flick-in, flick-out, arm-up and arm-down were not identified; the sketch printed "Unknown interrupt condition!" for some movements |

The wrist features expect the board worn like a watch, with the screen as the watch face, +Y at 12 o'clock (USB-C end) and +X at 3 o'clock. Held in a hand the results are less clear.
