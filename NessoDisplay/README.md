# NessoDisplay: the Nesso's native display class

Sketches that draw with `NessoDisplay` and `NessoTouch` from the `Arduino_Nesso_N1` library (LovyanGFX underneath, the same engine as M5GFX). This is the library the rest of the repo is compared against: `../GFX4A` (Arduino_GFX), `../Adafruit_ST7789`, `../LVGL` and `../M5GFX`. Board: `esp32:esp32:arduino_nesso_n1` (core 4.0.0).

## Basics

| Sketch | What it does |
|---|---|
| `DisplayShapes` | Shapes and fills |
| `DisplayText` | Text in landscape |
| `DisplayTouchCoordinates` | Prints touch coordinates (`NessoTouch`) |
| `PDQgraphicstest` | Drawing benchmark, same tests and serial output as `../GFX4A/PDQgraphicstest` so the timings compare directly |

## Ported from TFT_eSPI

From the Waveshare RP2350 Touch LCD 2 `TFT_eSPI` demos. TFT_eSPI itself doesn't support the ESP32-C6, but LovyanGFX's API is close, so these needed only small changes: `NessoDisplay tft;` instead of `TFT_eSPI`, landscape rotation, and the screen size.

| Sketch | What it does | Changes |
|---|---|---|
| `ColourTest` | Red, green and blue fills to check the colour order | Rotation only |
| `ColourWheel` | Colour wheel from arcs | `alphaBlend()` is a local helper (LovyanGFX has none); `drawArc(..., smooth)` became `fillArc` with a +90° angle offset (TFT_eSPI measures from 6 o'clock, LovyanGFX from 3 o'clock); the outer ring is not anti-aliased |
| `JuliaSet` | Julia fractal with a zoom counter, slow because of the float maths | Text cursor moved: LovyanGFX puts free-font text at its top, TFT_eSPI at its baseline |
| `BouncyCircles` | Bouncing numbered circles with an fps readout | Two half-screen DMA sprites became one 240x135 sprite pushed per frame; 24 circles, radius 8 to 16 |
| `SpriteRotatingCube` | Rotating 3D cube in a 128x128 sprite | Rotation only |
| `AllFreeFontsDemo` | Shows all 48 GFX free fonts, one per screen, with the font name on top | Loop rewritten: the original used fixed 320x240 positions and left leftovers on this screen |

## Status

All ten sketches were flashed and checked on the board.
