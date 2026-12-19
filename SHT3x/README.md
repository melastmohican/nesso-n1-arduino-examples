# SHT3x on the Nesso N1

Reads an SHT3x sensor (Sensirion SHT30/SHT31, or a clone such as the GXHT30C) with the `SHT31` library and shows °C, °F, humidity and a temperature graph on the screen and on Serial. It doesn't use the Modulino library, so a chip at 0x44 is never mistaken for an HS3003. Board: `esp32:esp32:arduino_nesso_n1`.

## Where the sensor can be

The sketch looks in this order and uses the first hit:

1. **Qwiic** (the Nesso's main I2C bus, SDA GPIO10, SCL GPIO8, 3.3 V) at **0x45**. 0x44 is the Nesso's own I/O expander, so an SHT3x on Qwiic must be set to its alternate address 0x45. The SHT-based Modulino Thermo is already at 0x45.
2. **Grove** (5 V, powered through `GROVE_POWER_EN`) at 0x44 or 0x45. Grove is not an I2C bus by default, so the sketch re-pins `Wire` onto it: **SDA = GPIO5 (white wire), SCL = GPIO4 (yellow wire)**. While `Wire` is on Grove the keys and expander pins are unusable.

It does not read both at once: the ESP32-C6 has one I2C controller, and the first sensor found wins. To test the Grove module, unplug the Qwiic one.

## Tested

| Sensor | Port | Address | Result |
|---|---|---|---|
| Modulino Thermo (new, SHT) | Qwiic | 0x45 | 23.5 °C, 39 %rH |
| Grove SHT31 | Grove | 0x44 | 23.3 °C, 43 %rH |

The screen's second line shows the address and bus. Not tested: a GXHT30C by itself on Qwiic.

## Related

`../Modulino` explains why the Modulino library fails on the Nesso.
