// LVGL 9 "Hello world" on the Nesso N1, drawing through NessoDisplay (LovyanGFX).
// Port of Waveshare RP2350 LVGL/lvgl_hello_world. The original used LVGL's TFT_eSPI driver, which does not
// support the ESP32-C6, so the display flush goes to NessoDisplay instead. Touch is the Nesso's NessoTouch.
// build.opt points LVGL at ../lv_conf.h, a copy of the global lv_conf.h with LV_USE_TFT_ESPI switched off.
#include <Arduino_Nesso_N1.h>
#include <lvgl.h>

NessoDisplay display;
NessoTouch touch;

#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 135

#define DRAW_BUF_SIZE (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))
uint32_t draw_buf[DRAW_BUF_SIZE / 4];

lv_obj_t *coordLabel;

uint32_t millis_cb(void) { return millis(); }

void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
  uint32_t w = lv_area_get_width(area);
  uint32_t h = lv_area_get_height(area);
  display.startWrite();
  display.pushImage(area->x1, area->y1, w, h, (lgfx::rgb565_t *)px_map);
  display.endWrite();
  lv_display_flush_ready(disp);
}

void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data) {
  int16_t x, y;
  if (touch.read(x, y)) {
    data->state = LV_INDEV_STATE_PRESSED;
    data->point.x = x;
    data->point.y = y;
    lv_label_set_text_fmt(coordLabel, "x:%d y:%d", x, y);
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }
}

void lv_example_hello_world(void) {
  lv_obj_t *screen = lv_obj_create(NULL);
  lv_screen_load(screen);

  lv_obj_t *label = lv_label_create(screen);
  lv_label_set_text(label, "Hello world!");
  lv_obj_center(label);

  coordLabel = lv_label_create(screen);
  lv_label_set_text(coordLabel, "touch the screen");
  lv_obj_align(coordLabel, LV_ALIGN_BOTTOM_MID, 0, -8);
}

void setup() {
  Serial.begin(115200);
  Serial.printf("LVGL Library Version: %d.%d.%d\n", lv_version_major(), lv_version_minor(), lv_version_patch());

  display.begin();
  display.setRotation(1);
  if (!touch.begin()) Serial.println("Touch controller not found");

  lv_init();
  lv_tick_set_cb(millis_cb);

  lv_display_t *disp = lv_display_create(SCREEN_WIDTH, SCREEN_HEIGHT);
  lv_display_set_flush_cb(disp, my_disp_flush);
  lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, my_touchpad_read);

  lv_example_hello_world();
}

void loop() {
  lv_task_handler();
  delay(5);
}
