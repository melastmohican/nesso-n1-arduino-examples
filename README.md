# Arduino Nesso N1 examples

Arduino sketches for the **Arduino Nesso N1**: an ESP32-C6 board with a 240x135 ST7789 screen, SX1262 LoRa radio, two keys (KEY1, KEY2), BMI270 IMU, FT6x36 touch, buzzer, IR transmitter, battery, and a Qwiic and a Grove connector. Some sketches come from Arduino's own Nesso examples, many are ports from other boards, and a few are new.

## Required Arduino IDE settings

| Setting | Value |
|---|---|
| Board | **Arduino Nesso N1** (`esp32:esp32:arduino_nesso_n1`, ESP32 core 4.0.0) |
| Library | **Arduino_Nesso_N1** (Library Manager). Every sketch uses it unless noted |

Per-folder extra libraries are listed below.

## Secrets

Wi-Fi and cloud sketches read credentials from `arduino_secrets.h`, which is **not in the repo**. In `wifiConnect/`, `MatterLightBulb/` and `ArduinoIoTCloud/CloudLed/`, copy `arduino_secrets.h.example` to `arduino_secrets.h` and fill it in.

---

## Examples

### [`Games/`](Games/): DinoGame, Asteroids, Snake, SolarSystem

Four small games and animations. Tilt controls use the IMU. See [`Games/README.md`](Games/README.md).

### Display libraries compared

The same 240x135 ST7789 screen, driven five ways:

| Folder | Library | Notes |
|---|---|---|
| [`NessoDisplay/`](NessoDisplay/) | NessoDisplay (LovyanGFX) | The library's native display class: basics, the benchmark, and six TFT_eSPI demos ported over. See its README |
| [`GFX4A/`](GFX4A/) | Arduino_GFX (`GFX Library for Arduino` 1.7.0) | 10 ports from a Waveshare AMOLED repo, plus LVGL and an image viewer. See [`GFX4A/README.md`](GFX4A/README.md) |
| [`Adafruit_ST7789/`](Adafruit_ST7789/) | Adafruit ST7735 and ST7789 + Adafruit GFX | Graphics test, CPU temperature monitor, Philips pattern. See its README |
| [`LVGL/`](LVGL/) | LVGL 9.6.1 | Hello world with touch. See its README for the `lv_conf.h` setup |
| [`M5GFX/`](M5GFX/) | M5GFX 0.3.1 with its own board auto-detect | 10 of M5Stack's `examples/Basic`, trimmed to Nesso-only. Same LovyanGFX engine as NessoDisplay, different setup. See its README |

TFT_eSPI was tried and does not support the ESP32-C6.

### [`BMI270/`](BMI270/): IMU

Accelerometer and gyro sketches: the minimal `IMU`, plus `IMUAdvanced`, `IMUBasic` and `IMUCalibrated` ported from QMI8658 examples. See [`BMI270/README.md`](BMI270/README.md).

### [`Modulino/`](Modulino/) and [`SHT3x/`](SHT3x/): temperature sensors

The Modulino Thermo does not work with the stock Arduino example on the Nesso because the Nesso's I/O expander answers at 0x44. `Modulino/` has the analysis, a workaround for the new Thermo, and a link to the upstream issue. `SHT3x/` reads an SHT3x on Qwiic (0x45) or Grove (0x44). Libraries: `Arduino_Modulino`, `SHT31` (Rob Tillaart).

### Other sketches

| Folder | What it does | Extra library |
|---|---|---|
| [`NESSON1_factory_sketch/`](NESSON1_factory_sketch/) | The factory sketch (CC0): animated logo and drag-to-reveal | |
| `UserButtons` | Prints KEY1 and KEY2 state | |
| `HwInfo` | Chip and system info on Serial and screen, LED blink | |
| `I2C_Scan` | I2C bus scanner | |
| `BatteryStatus`, `BatteryDisplay` | Battery state on Serial / screen | |
| `Buzzer`, `BuzzerWithTone` | Passive buzzer on GPIO 11: three patterns, and the Imperial March (KEY1 restart, KEY2 stop) | |
| `InfraredTransmitter` | IR transmit | `IRremote` 4.x from Library Manager (not compile-checked here: the copy on the author's machine is an old pre-4.x checkout that fails on `avr/interrupt.h`) |
| `wifiConnect` | Wi-Fi connection (needs `arduino_secrets.h`) | |
| `BLEBeacon`, `BLEActiveScanner`, `BLEBlinky`, `BLEServer` | BLE advertising, scanning, Nordic LED-button service, GATT server | |
| `LoRa/` | SX1262 transmitter, receiver, blocking receiver, ping-pong, sensor transmitter / receiver, and a LoRaWAN join sniffer (US915 sub-band 2) (915 MHz; change the frequency for your region) | `RadioLib` |
| [`LoRaWAN/`](LoRaWAN/) | The Things Network (LoRaWAN, US915) telemetry and LED downlink, like `CloudLed` over LoRa (needs a gateway in range and `arduino_secrets.h`; join verified against a ChirpStack bench setup, not yet on TTN) | `RadioLib` |
| `MatterLightBulb`, `ZigbeeLightBulb` | Matter and Zigbee light (Zigbee only compiles with Tools → Zigbee mode: Zigbee end device) | |
| `ArduinoIoTCloud/CloudLed` | Arduino Cloud light bulb on screen (needs `arduino_secrets.h`) | `ArduinoIoTCloud` |

## Hardware notes

- The **Qwiic** connector is the main I2C bus (SDA GPIO10, SCL GPIO8, 3.3 V). It is shared with the touch panel (0x38), the IMU (0x68) and two I/O expanders (0x43, 0x44). Any Qwiic device at 0x43, 0x44, 0x38 or 0x68 will collide.
- The **Grove** connector is GPIO5 (white) and GPIO4 (yellow) at 5 V, powered through `GROVE_POWER_EN`. It is not an I2C bus by default.
- The ESP32-C6 has **one** I2C controller, so `Wire1` is not a second bus.
- LCD: DC 16, CS 17, SCK 20, MOSI 21. Buzzer: GPIO 11.

## Pinout

[![Nesso N1 pinout](https://docs.arduino.cc/static/7578ffbe81aad6d61ad01e1850ef03d3/cd13d/simple-pinout.png)](https://docs.arduino.cc/resources/pinouts/TPX00227-full-pinout.pdf)

Official Arduino pinout (PDF, CC BY-SA 4.0): https://docs.arduino.cc/resources/pinouts/TPX00227-full-pinout.pdf
Datasheet: https://docs.arduino.cc/resources/datasheets/TPX00227-datasheet.pdf
Product page: https://docs.arduino.cc/hardware/nesso-n1/

The tables below are copied from that PDF and the board package's `pins_arduino.h`, for quick reference in code.

**ESP32-C6 GPIOs**

| Function | Pin | Name in code |
|---|---|---|
| I2C SDA / SCL (Qwiic, touch, IMU, expanders, charger, fuel gauge) | GPIO10 / GPIO8 | `SDA`, `SCL` |
| SPI MOSI / MISO / SCK (LCD and LoRa share it) | GPIO21 / GPIO22 / GPIO20 | `MOSI`, `MISO`, `SCK` |
| LCD chip select / data-command | GPIO17 / GPIO16 | `LCD_CS`, `LCD_RS` |
| LoRa chip select / busy / IRQ | GPIO23 / GPIO19 / GPIO15 | `LORA_CS`, `LORA_BUSY`, `LORA_IRQ` |
| IMU and touch interrupt | GPIO3 | `SYS_IRQ` |
| Buzzer | GPIO11 | `BEEP_PIN` |
| IR emitter | GPIO9 | `IR_TX_PIN` |
| Grove | GPIO5 (white), GPIO4 (yellow) | `GROVE_IO_0`, `GROVE_IO_1` |
| Expansion port | GPIO7, GPIO2, GPIO6 | `D1`, `D2`, `D3` |
| USB | GPIO12 (D-), GPIO13 (D+) | |

**I/O expanders** (PI4IOE5V6408, on the I2C bus; use `pinMode`, `digitalWrite` and `digitalRead` with the names below once `Arduino_Nesso_N1.h` is included)

| Expander (address) | Pin | Name in code |
|---|---|---|
| E0 (0x43) | P0 / P1 | `KEY1` / `KEY2` |
| E0 (0x43) | P5 / P6 / P7 | `LORA_LNA_ENABLE` / `LORA_ANTENNA_SWITCH` / `LORA_ENABLE` (LoRa reset) |
| E1 (0x44) | P0 | `POWEROFF` |
| E1 (0x44) | P1 / P6 | `LCD_RESET` / `LCD_BACKLIGHT` |
| E1 (0x44) | P2 | `GROVE_POWER_EN` |
| E1 (0x44) | P5 | `VIN_DETECT` |
| E1 (0x44) | P7 | `LED_BUILTIN` (green) |

**8-pin expansion port** (compatible with the M5StickC HAT series): 1 GND, 2 +5V, 3 D1 (GPIO7), 4 D2 (GPIO2), 5 D3 (GPIO6), 6 battery (unregulated 3 to 4.2 V, output only, do not back-feed), 7 +3V3, 8 +5V.

**I2C addresses on the Qwiic bus:** 0x38 touch (FT6336), 0x43 and 0x44 expanders, 0x49 battery charger (AW32001), 0x55 fuel gauge (BQ27220), 0x68 IMU (BMI270). Anything you add on Qwiic must avoid these.

## Provenance and testing

Sketches marked "port" in their folder READMEs or header comments were ported from the named repo. Everything under `Games/`, `GFX4A/`, `BMI270/`, `Adafruit_ST7789/`, `LVGL/`, `Modulino/` and `SHT3x/` was flashed and checked on a Nesso N1, except as noted in the folder READMEs.

## License

MIT, see [`LICENSE`](LICENSE). That covers the code written for this repo. Third-party material keeps its own terms:

- **Chrome dino and cactus sprites** (`Games/DinoGame`) are cut from Chromium's offline sprite sheet. Chromium is BSD-3-Clause licensed; its exact notice is kept in [`Games/DinoGame/LICENSE.chromium`](Games/DinoGame/LICENSE.chromium).
- **`NESSON1_factory_sketch/`** is Arduino's factory sketch, released as CC0. Its `LICENSE.txt` stays in that folder.
- **Ported sketches** (Waveshare, XIAO nRF54LM20A, reTerminal E1002 and others) were rewritten for the Nesso; each header comment or folder README names its source, and the source's license applies to the parts that remain from it.
- **`BuzzerWithTone`** uses melody data adapted from Robson Couto's `arduino-songs` (https://github.com/robsoncouto/arduino-songs), which has no license file.
- The forum-thread games (`Snake`, `SolarSystem`, `Asteroids`) are new code; the threads are credited in `Games/README.md`.
