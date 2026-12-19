# M5GFX on the Nesso N1

Examples from M5Stack's M5GFX repo, `examples/Basic` (https://github.com/m5stack/M5GFX/tree/master/examples/Basic), run on the Arduino Nesso N1. Board: `esp32:esp32:arduino_nesso_n1` (core 4.0.0). Library: **M5GFX** 0.3.1 (Library Manager). M5GFX is MIT licensed; the sketches are M5Stack's, trimmed for the Nesso (see below).

## Is this a different library?

Less than the other folders. M5GFX is built on LovyanGFX, and `NessoDisplay` in `Arduino_Nesso_N1` (used by the top-level sketches) is an `lgfx::LGFX_Device` from that same engine. The difference is how the display is set up:

| | Setup | Panel and backlight config |
|---|---|---|
| `NessoDisplay` | `NessoDisplay display;` | Written by hand in the Nesso library |
| M5GFX (this folder) | `M5GFX display;` | M5GFX auto-detects the board (`board_ArduinoNessoN1`) and configures the panel, the I/O-expander backlight and touch itself |

So these sketches don't include `Arduino_Nesso_N1.h` at all. It's a check that M5GFX's own Nesso support works, and a way to compare drawing speed and behavior of the same engine through two setups. The other comparisons are `../GFX4A` (Arduino_GFX), `../Adafruit_ST7789` and `../LVGL`.

## Sketches

| Sketch | What it does |
|---|---|
| `AnalogMeter` | Analog gauge, flips rotation periodically |
| `BarGraph` | Animated bar graph |
| `DisplayRotation` | Cycles through the screen rotations |
| `GameOfLife` | Conway's Game of Life |
| `LongTextScroll` | Scrolling long text |
| `ScrollGraph` | Scrolling line graph |
| `SpinTile` | Spinning image tiles |
| `TextLogScroll` | Scrolling text log |
| `TouchTest` | Draws where the touch panel is pressed |
| `drawImageData` | Draws image data embedded in the sketch |

All compile for the Nesso N1. Which ones were checked on the board is noted under Status.

## What was removed

The originals are written for every M5Stack display, so each sketch was trimmed to Nesso-only code:

- the commented-out alternatives for other displays (`M5UnitOLED`, `M5UnitLCD`, `M5UnitGLASS2`, `M5AtomDisplay`, `M5UnitPoEP4DisplayOut`);
- the e-paper branches (`isEPD()`, `setEpdMode(...)`, inverted display, the M5Paper and CoreInk zoom cases);
- the large-screen (over 800 px) scale branch in `SpinTile`;
- the commented SD, SPIFFS, HTTP and WiFi hints in `drawImageData`.

The drawing code is otherwise untouched. The `width() < height()` rotation checks stay, because the Nesso's native orientation is portrait. `TextLogScroll` still contains both of the original's variants, with and without a canvas, switched by the `//*` comment trick.

## Not ported

- `TFT_graphicstest_PDQ`: the same test already exists as `../PDQgraphicstest` and `../GFX4A/PDQgraphicstest`, so the three libraries can be timed against each other.
- `DisplayRotationButton`: needs M5Unified and an M5 button object the Nesso doesn't have.
- `VlwFont`, `LvglFont`: need font files on flash or the LVGL library; not attempted.

## Status

All 10 sketches were flashed and checked on the board, including touch (`TouchTest`). M5GFX auto-detects the Nesso N1 without `Arduino_Nesso_N1.h`.
