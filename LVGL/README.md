# LVGL on the Nesso N1

Both sketches were flashed and tested on the board (screen and touch).

LVGL 9.6.1 ("lvgl" library) on the Nesso N1, with the Nesso's own touch controller (`NessoTouch`, FT6x36).

## Sketches

| Sketch | Draws through | What it shows |
|---|---|---|
| `lvgl_hello_world` | NessoDisplay (LovyanGFX) | "Hello world!" and the touch coordinates. Port of the Waveshare RP2350 `LVGL/lvgl_hello_world` |
| `../GFX4A/LVGL_Arduino_v9` | Arduino_GFX | A label, a "Touch me" button with a click counter, and the touch coordinates. Port of `GFX4A/LVGL_Arduino_v9` |

Same LVGL, two display libraries: only the flush callback differs (`display.pushImage(...)` against
`gfx->draw16bitRGBBitmap(...)`).

## The lv_conf.h override

A global `lv_conf.h` copied from `lv_conf_template.h` into the Arduino `libraries/` folder usually has
`LV_USE_TFT_ESPI 1`. That makes LVGL pull in TFT_eSPI, which does not support the ESP32-C6 and breaks the
build. Instead of editing a global file, each LVGL sketch folder has its own `lv_conf.h` (a copy of the
template with `LV_USE_TFT_ESPI 0`) and a one-line `build_opt.h` next to it:

```
-DLV_CONF_INCLUDE_SIMPLE
```

That tells LVGL to include `lv_conf.h` from the include path, where the sketch's own copy is found first.
No absolute paths, so it works wherever the repo is checked out. The sketches that do this are
`lvgl_hello_world` here and `../GFX4A/LVGL_Arduino_v9`.

The file must be called `build_opt.h` (the ESP32 core reads that name; a `build.opt` file is silently ignored).

## Notes

- Touch coordinates are passed to LVGL as the controller reports them, the same way `NessoDisplay/DisplayTouchCoordinates` uses them with rotation 1. Checked on the board: touch lands where you press in both sketches, so no swap or flip is needed.
- Draw buffer: 1/10 of the screen in `lvgl_hello_world`, 40 lines in `LVGL_Arduino_v9`; both use partial render mode.
