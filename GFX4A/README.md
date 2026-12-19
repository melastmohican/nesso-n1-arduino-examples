# GFX4A: Arduino_GFX on the Nesso N1

Sketches ported from the Waveshare ESP32-S3 Touch AMOLED 1.64" `GFX4A` examples to the
Arduino Nesso N1, using the **Arduino_GFX** library (`GFX Library for Arduino` 1.7.0)
instead of `NessoDisplay` (LovyanGFX). Board: `esp32:esp32:arduino_nesso_n1` (core 4.0.0).

## Sketches

| Sketch | What it does |
|---|---|
| `HelloWorld` | Minimal display bring-up, random-size text |
| `AnalogClock` | Analog + digital clock from compile time |
| `AnalogClockNTP` | Same clock, time from NTP (Pacific, auto DST). Needs `arduino_secrets.h` with `SECRET_WIFI_SSID` and `SECRET_WIFI_PASS` |
| `ESPWiFiAnalyzer` | 2.4 GHz channel graph (the C6 has no 5 GHz) |
| `PDQgraphicstest` | Drawing benchmark; timings on serial and screen |
| `U8g2FontHelloWorld` | U8g2 fonts through Arduino_GFX (a feature NessoDisplay doesn't have). Needs the `U8g2` library |
| `AsciiTable` | Character table, shown as two pages of 128 (the screen is too short for 256 at once) |
| `SetTextBound` | Text wrapped and clipped inside a box, random size and color |
| `ImgViewerPROGMEM` | Draws a 100x71 RGB565 picture from flash, first at the corner, then at random positions every second |
| `LVGL_Arduino_v9` | LVGL 9 drawing through Arduino_GFX, with Nesso touch. Needs `build_opt.h` (see [`../LVGL/README.md`](../LVGL/README.md)) |
| `Zermatt` | Photo on screen, from `Zermatt_240x135.c` (see [Image conversion](#image-conversion)) |
| `Zermatt-Snow` | Same photo with falling snow over it, about 24 FPS. Fall speed is `FALL_STEP_MS` (set to 90) |

The NessoDisplay version of the benchmark is `../NessoDisplay/PDQgraphicstest`. It runs the same tests in the
same order with the same output.

## Image conversion

The Waveshare photo (456x280 JPG) was centre-cropped to 16:9 and resized to 240x135, then packed as RGB565.
Preview of the resized image (the sketches use the `.c` array, not the PNG): [`Zermatt_240x135.png`](Zermatt_240x135.png)

![Zermatt 240x135](Zermatt_240x135.png)

Each sketch folder holds its own copy of the array, `Zermatt_240x135.c` (64,800 bytes, `const unsigned char Zermat_240x135_map[]`).
To redo the conversion from the original JPG:

```sh
magick Zermatt_456x280.jpg -gravity center -crop 456x257+0+0 +repage -filter Lanczos -resize 240x135! Zermatt_240x135.png
magick Zermatt_240x135.png -depth 8 rgb:z.rgb
# pack each pixel as ((r&0xF8)<<8)|((g&0xFC)<<3)|(b>>3), written low byte first
```

## Display setup

The panel is an ST7789, 240x135, on SPI. Reset and backlight are on the I/O expander, so
Arduino_GFX gets no RST/BL pin and the sketch drives them itself.

```cpp
#include <Arduino_Nesso_N1.h>   // only for LCD_RESET / LCD_BACKLIGHT, not NessoDisplay
#include <Arduino_GFX_Library.h>

Arduino_DataBus *bus = new Arduino_ESP32SPI(16 /* DC */, 17 /* CS */, 20 /* SCK */, 21 /* MOSI */, GFX_NOT_DEFINED);
Arduino_GFX *gfx = new Arduino_ST7789(bus, GFX_NOT_DEFINED /* RST */, 1 /* rotation */, true /* IPS */,
                                      135, 240, 52, 40, 53, 40);

// setup(): pulse LCD_RESET low for 20 ms, high, wait 120 ms; gfx->begin(); LCD_BACKLIGHT high
```

- Rotation 1 gives 240x135 landscape.
- Column/row offsets `52, 40` and `53, 40` place the 240x135 window correctly on the 240x320 controller RAM.
- The clocks and the analyzer draw into an `Arduino_Canvas` (240x135, 64 KB) and call `flush()` once per frame, so there is no flicker.

## Benchmark: Arduino_GFX vs NessoDisplay

`PDQgraphicstest`, microseconds per test, lower is better. Arduino_GFX is the first run
(a second run matched within 1%). Both draw straight to the panel with no canvas.

| Test | Arduino_GFX | NessoDisplay | Faster |
|---|---:|---:|---|
| Screen fill | 71,376 | 68,450 | NessoDisplay, 4% |
| Text | 17,045 | 30,817 | Arduino_GFX, 1.8x |
| Pixels | 707,137 | 596,928 | NessoDisplay, 16% |
| Lines | 457,008 | 313,477 | NessoDisplay, 31% |
| H/V lines | 7,988 | 7,368 | NessoDisplay, 8% |
| Rects, filled | 69,657 | 67,772 | NessoDisplay, 3% |
| Rects, outline | 4,868 | 4,062 | NessoDisplay, 17% |
| Triangles, filled | 36,811 | 29,067 | NessoDisplay, 21% |
| Triangles, outline | 20,003 | 14,290 | NessoDisplay, 29% |
| Circles, filled | 39,550 | 30,411 | NessoDisplay, 23% |
| Circles, outline | 44,875 | 29,260 | NessoDisplay, 35% |
| Arcs, filled | 30,215 | 29,267 | NessoDisplay, 3% |
| Arcs, outline | 53,107 | 57,502 | Arduino_GFX, 8% |
| Round rects, filled | 76,832 | 68,967 | NessoDisplay, 10% |
| Round rects, outline | 15,829 | 8,777 | NessoDisplay, 1.8x |

Reading it:

- Fills (screen fill, filled rectangles) are within 4%: the SPI bus is the limit, not the library.
- NessoDisplay wins most shape and line tests; Arduino_GFX wins text by a wide margin.
- The arc tests are not like-for-like: the libraries measure angles from different starting points, so the arcs drawn differ.
- Not checked: the SPI clock each library actually uses.

## Not ported

- `Clock` (RP2350 repo): overlaps `AnalogClock`, so it was deleted after testing.
- TFT_eSPI demos (10 sketches, RP2350 repo): TFT_eSPI 2.5.43 has no ESP32-C6 support (processor files exist for ESP32, S3 and C3 only), so they do not compile on the Nesso. Tried and removed; the TFT_eSPI library and its config were never modified.

## Porting notes (Arduino_GFX to NessoDisplay)

- `RGB565_*` names are kept in the NessoDisplay port, defined as `uint16_t`. LovyanGFX treats plain `int` colors as RGB888.
- `fillArc`/`drawArc` take (outer, inner) radii in Arduino_GFX and (inner, outer) in LovyanGFX.
- `NessoDisplay::begin()` handles reset and backlight; with Arduino_GFX you do it yourself.
- The Waveshare sketches' QSPI bus, CO5300 panel and 280x456 layout don't apply; all layouts here are rescaled to 240x135.
