// LVGL 9 on the Nesso N1, drawing through Arduino_GFX (ST7789 240x135).
// Port of Waveshare RP2350 GFX4A/LVGL_Arduino_v9. Touch comes from the Nesso's own FT6x36 (NessoTouch).
// The project's global lv_conf.h turns on LV_USE_TFT_ESPI (not supported on the ESP32-C6), so build.opt
// points LVGL at ../LVGL/lv_conf.h, an identical copy with that one switch off.
#include <Arduino_Nesso_N1.h>  // expander pins (LCD_RESET, LCD_BACKLIGHT) and NessoTouch
#include <lvgl.h>
#include <Arduino_GFX_Library.h>

// Nesso N1: ST7789 240x135 on SPI. Reset/backlight live on the I/O expander.
Arduino_DataBus *bus = new Arduino_ESP32SPI(16 /* DC */, 17 /* CS */, 20 /* SCK */, 21 /* MOSI */, GFX_NOT_DEFINED);
Arduino_GFX *gfx = new Arduino_ST7789(
    bus, GFX_NOT_DEFINED /* RST */, 1 /* rotation */, true /* IPS */,
    135, 240, 52, 40, 53, 40);

NessoTouch touch;

uint32_t screenWidth, screenHeight, bufSize;
lv_display_t *disp;
lv_color_t *disp_draw_buf;
lv_obj_t *coordLabel;
lv_obj_t *btnLabel;
int clicks = 0;

uint32_t millis_cb(void) { return millis(); }

// LVGL calls this when a rendered area has to go to the panel
void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
  uint32_t w = lv_area_get_width(area);
  uint32_t h = lv_area_get_height(area);
  gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *)px_map, w, h);
  lv_disp_flush_ready(disp);
}

// Touchpad read: NessoTouch gives raw panel coordinates (same as the DisplayTouchCoordinates sketch)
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

static void btn_event_cb(lv_event_t *e) {
  clicks++;
  lv_label_set_text_fmt(btnLabel, "Clicked %d", clicks);
}

void setup() {
  Serial.begin(115200);
  Serial.println("Arduino_GFX LVGL_Arduino_v9 on Nesso N1");
  Serial.printf("LVGL V%d.%d.%d\n", lv_version_major(), lv_version_minor(), lv_version_patch());

  // Panel reset, then init, then backlight (expander pins)
  pinMode(LCD_RESET, OUTPUT);
  digitalWrite(LCD_RESET, LOW);
  delay(20);
  digitalWrite(LCD_RESET, HIGH);
  delay(120);
  if (!gfx->begin()) Serial.println("gfx->begin() failed!");
  gfx->fillScreen(RGB565_BLACK);
  pinMode(LCD_BACKLIGHT, OUTPUT);
  digitalWrite(LCD_BACKLIGHT, HIGH);

  if (!touch.begin()) Serial.println("Touch controller not found");

  lv_init();
  lv_tick_set_cb(millis_cb);

  screenWidth = gfx->width();
  screenHeight = gfx->height();
  bufSize = screenWidth * 40;  // 40 lines, partial rendering

  disp_draw_buf = (lv_color_t *)heap_caps_malloc(bufSize * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!disp_draw_buf) disp_draw_buf = (lv_color_t *)heap_caps_malloc(bufSize * 2, MALLOC_CAP_8BIT);
  if (!disp_draw_buf) {
    Serial.println("LVGL disp_draw_buf allocate failed!");
    return;
  }

  disp = lv_display_create(screenWidth, screenHeight);
  lv_display_set_flush_cb(disp, my_disp_flush);
  lv_display_set_buffers(disp, disp_draw_buf, NULL, bufSize * 2, LV_DISPLAY_RENDER_MODE_PARTIAL);

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, my_touchpad_read);

  lv_obj_t *label = lv_label_create(lv_scr_act());
  lv_label_set_text_fmt(label, "Hello Arduino, I'm LVGL! (V%d.%d.%d)", lv_version_major(), lv_version_minor(), lv_version_patch());
  lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 8);

  lv_obj_t *btn = lv_button_create(lv_scr_act());
  lv_obj_align(btn, LV_ALIGN_CENTER, 0, 5);
  lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_CLICKED, NULL);
  btnLabel = lv_label_create(btn);
  lv_label_set_text(btnLabel, "Touch me");
  lv_obj_center(btnLabel);

  coordLabel = lv_label_create(lv_scr_act());
  lv_label_set_text(coordLabel, "x:- y:-");
  lv_obj_align(coordLabel, LV_ALIGN_BOTTOM_MID, 0, -8);

  Serial.println("Setup done");
}

void loop() {
  lv_task_handler();
  delay(5);
}
