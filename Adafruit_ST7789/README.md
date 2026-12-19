# Adafruit_ST7789: Adafruit ST7789 library on the Nesso N1

Sketches ported from the Waveshare RP2350 Touch LCD 2 repo to the Arduino Nesso N1 (ST7789, 240x135),
using the **Adafruit ST7789** library (`Adafruit ST7735 and ST7789 Library` 1.12.0 with `Adafruit GFX`).
Board: `esp32:esp32:arduino_nesso_n1` (core 4.0.0). It is the third library for this panel, next to
Arduino_GFX (`../GFX4A`) and NessoDisplay/LovyanGFX (the other Nesso sketches).

## Sketches

| Sketch | What it does |
|---|---|
| `graphicstest_st7789` | Adafruit's standard test: text, lines, rectangles, circles, round rects, triangles, media buttons, then screen inversion on a loop |
| `cpu_temperature_monitor` | Splash bitmap, then the ESP32-C6 internal temperature on screen (the RP2350 original read `analogReadTemp()`; this uses `temperatureRead()`) |
| `Philips_Pattern_Demo` | The Philips PM5544 TV test pattern, 180x135 (4:3) in the middle of the screen so the circles stay round. `generate_pattern.py` rebuilds `pattern.h` from `original_pm5544.png` using ImageMagick (no Pillow needed) |

## Display setup

Reset and backlight are on the I/O expander, so the library gets no RST pin and the sketch drives them.
The library applies the 135x240 panel offsets itself.

```cpp
#include <Arduino_Nesso_N1.h>   // only for LCD_RESET / LCD_BACKLIGHT, not NessoDisplay
#include <Adafruit_ST7789.h>

Adafruit_ST7789 tft = Adafruit_ST7789(&SPI, 17 /* CS */, 16 /* DC */, -1 /* RST */);   // SPI = default bus, SCK 20, MOSI 21

// setup(): pulse LCD_RESET low 20 ms, high, wait 120 ms; tft.init(135, 240); tft.setRotation(1); LCD_BACKLIGHT high
```

## Notes

- `invertDisplay(true)` is kept in `Philips_Pattern_Demo` as in the original; the library's init already turns inversion on.
- All three were flashed and the screens look right (orientation and colours confirmed).
