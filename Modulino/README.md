# Modulino Thermo on the Nesso N1

Port of the Arduino Modulino `Thermo_Basic` example, with the readings also on the screen. Board: `esp32:esp32:arduino_nesso_n1` (core 4.0.0), Arduino_Modulino 0.10.0.

## Result

| Board | Modulino Thermo | Stock `Thermo_Basic` |
|---|---|---|
| Uno R4 WiFi (Qwiic) | old (HS3003, 0x44) | works |
| Uno R4 WiFi (Qwiic) | new (SHT, 0x45) | works |
| Nesso N1 (Qwiic) | old (HS3003, 0x44) | constant junk (-39.84 °C, ~0.8 %rH) |
| Nesso N1 (Qwiic) | new (SHT, 0x45) | constant junk (-39.52 °C, 0.99 %rH) |

Only the new SHT-based Thermo can work on the Nesso, and only with the workaround below. The old one cannot.

## Why the stock example fails on the Nesso

- The Qwiic connector is the Nesso's main I2C bus (SDA GPIO10, SCL GPIO8, 3.3 V). It is shared with the touch panel (0x38), the IMU (0x68) and two I/O expanders at 0x43 and 0x44.
- `ModulinoThermo::begin()` probes 0x44. If something answers, it assumes the old HS3003 Thermo and uses that driver. Otherwise it uses `SHT31(0x45)`.
- On the Nesso the expander always answers at 0x44, so the library picks the wrong driver. The old Thermo's fixed address 0x44 is the expander's address, so it can't work at all.
- Reported upstream: https://github.com/arduino-libraries/Arduino_Modulino/issues/90

## Sketches

| Folder | What it is |
|---|---|
| `Thermo_Basic` | The stock example, unchanged, kept as the failing reference |
| `Thermo_Basic_Nesso` | The stock example plus the minimal workaround, only the lines marked `(*)` differ. Serial output only; this is what was attached to the upstream issue |
| `ThermoBasic` | The full port: finds the Thermo on Qwiic, shows °C, °F, humidity bar and a 120-sample temperature graph on screen, same Serial output |

## The workaround

`begin()` can't be steered, so the sketch hands the object its SHT31 driver directly:

```cpp
#include <SHT31.h>
#define private public
#include <Arduino_Modulino.h>
#undef private
...
thermo._sensor_sht31 = new SHT31(0x45, &Wire);
thermo.initialized = thermo._sensor_sht31->begin();
```

It needs private-member access, so it is a workaround, not a clean fix. Subclassing `TwoWire` to hide 0x44 doesn't work: `TwoWire::begin()` is `override final` in this core, and the ESP32-C6 has one I2C controller, so `Wire1` is not a second bus.

## Notes

- A bus scan is printed on Serial at start. Besides the Thermo it lists the board's own devices: 0x38 touch, 0x43 and 0x44 expanders, 0x49 battery charger (AW32001), 0x55 fuel gauge (BQ27220) and 0x68 IMU.
- For a plain SHT3x on the Grove port see `../SHT3x`.
