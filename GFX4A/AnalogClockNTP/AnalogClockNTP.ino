// Port of Waveshare GFX4A/AnalogClockNTP to the Nesso N1 (Arduino_GFX, ST7789 240x135).
// Wi-Fi + NTP, Pacific time with automatic DST. Credentials: arduino_secrets.h
// (the original's incremental "erase only the old hand" cache is dropped: a full
// redraw into the canvas is fast enough at 240x135.)
#include <Arduino_Nesso_N1.h>  // expander pins (LCD_RESET, LCD_BACKLIGHT) only, not NessoDisplay
#include <Arduino_GFX_Library.h>
#include <WiFi.h>
#include "arduino_secrets.h"

// Nesso N1: ST7789 240x135 on SPI. Reset/backlight live on the I/O expander.
Arduino_DataBus *bus = new Arduino_ESP32SPI(16 /* DC */, 17 /* CS */, 20 /* SCK */, 21 /* MOSI */, GFX_NOT_DEFINED);
Arduino_GFX *output_display = new Arduino_ST7789(
    bus, GFX_NOT_DEFINED /* RST */, 1 /* rotation */, true /* IPS */,
    135, 240, 52, 40, 53, 40);

// Full-screen in-RAM canvas (240x135x2 = 64 KB): draw off-screen, flush once per frame, no flicker.
Arduino_Canvas *gfx = new Arduino_Canvas(240, 135, output_display, 0, 0);

static void nessoPanelOn() {
  pinMode(LCD_RESET, OUTPUT);
  digitalWrite(LCD_RESET, LOW);
  delay(20);
  digitalWrite(LCD_RESET, HIGH);
  delay(120);
}
static void nessoBacklightOn() {
  pinMode(LCD_BACKLIGHT, OUTPUT);
  digitalWrite(LCD_BACKLIGHT, HIGH);
}

#define BACKGROUND RGB565_BLACK
#define SIXTIETH_RADIAN 0.10471976
#define RIGHT_ANGLE_RADIAN 1.5707963

static const int16_t cx = 67, cy = 67, radius = 64;  // dial on the left, readout on the right

static void drawMarks(int16_t innerR1, int16_t outerR1, int16_t innerR2, int16_t outerR2, int16_t innerR3, int16_t outerR3) {
  for (uint8_t i = 0; i < 60; i++) {
    int16_t innerR, outerR;
    uint16_t c;
    if ((i % 15) == 0)      { innerR = innerR1; outerR = outerR1; c = RGB565_WHITE; }
    else if ((i % 5) == 0)  { innerR = innerR2; outerR = outerR2; c = RGB565_WHITE; }
    else                    { innerR = innerR3; outerR = outerR3; c = RGB565_DARKGREY; }
    float a = (SIXTIETH_RADIAN * i) - RIGHT_ANGLE_RADIAN;
    float x = cos(a), y = sin(a);
    gfx->drawLine(x * outerR + cx, y * outerR + cy, x * innerR + cx, y * innerR + cy, c);
  }
}

static void drawHand(float rad, float len, int w, uint16_t color) {
  int hx = cx + cos(rad) * len, hy = cy + sin(rad) * len;
  float perp = rad + 1.5707963;
  int dx = cos(perp) * w, dy = sin(perp) * w;
  gfx->fillTriangle(cx - dx, cy - dy, cx + dx, cy + dy, hx, hy, color);
}

static void draw_clock(int h, int m, int s, const char *label) {
  gfx->fillScreen(BACKGROUND);

  gfx->drawCircle(cx, cy, radius, RGB565_WHITE);
  gfx->drawCircle(cx, cy, radius - 1, RGB565_WHITE);
  drawMarks(radius - 11, radius - 3, radius - 8, radius - 3, radius - 5, radius - 3);

  float s_rad = (s * 6.0 - 90.0) * 0.0174532925;
  float m_rad = ((m + s / 60.0) * 6.0 - 90.0) * 0.0174532925;
  float h_rad = ((h % 12 + m / 60.0) * 30.0 - 90.0) * 0.0174532925;

  drawHand(h_rad, radius * 0.52, 3, RGB565_WHITE);
  drawHand(m_rad, radius * 0.76, 2, RGB565_CYAN);
  int sx = cx + cos(s_rad) * (radius * 0.86), sy = cy + sin(s_rad) * (radius * 0.86);
  gfx->drawLine(cx, cy, sx, sy, RGB565_RED);
  gfx->fillCircle(sx, sy, 2, RGB565_RED);
  gfx->fillCircle(cx, cy, 5, RGB565_WHITE);
  gfx->fillCircle(cx, cy, 2, RGB565_RED);

  // Digital readout, right side
  char buf[12];
  snprintf(buf, sizeof(buf), "%02d:%02d", h, m);
  gfx->setTextSize(3);  // 5 chars x 18 px = 90 px, fits the 100 px right of the dial
  gfx->setTextColor(RGB565_YELLOW);
  gfx->setCursor(140, 45);
  gfx->print(buf);
  snprintf(buf, sizeof(buf), ":%02d", s);
  gfx->setTextSize(2);
  gfx->setTextColor(RGB565_RED);
  gfx->setCursor(140, 80);
  gfx->print(buf);

  gfx->setTextSize(1);
  gfx->setTextColor(RGB565_GREEN);
  gfx->setCursor(140, 120);
  gfx->print(label);

  gfx->flush();  // push the whole frame in one SPI burst
}

static const char *TIMEZONE = "PST8PDT,M3.2.0,M11.1.0";  // Pacific Time, automatic DST

static void status(const char *line1, const char *line2) {
  gfx->fillScreen(BACKGROUND);
  gfx->setTextSize(2);
  gfx->setTextColor(RGB565_WHITE);
  gfx->setCursor(10, 40);
  gfx->print(line1);
  gfx->setTextSize(1);
  gfx->setTextColor(RGB565_GREEN);
  gfx->setCursor(10, 80);
  gfx->print(line2);
  gfx->flush();
}

void setup(void) {
  Serial.begin(115200);
  nessoPanelOn();
  if (!gfx->begin()) Serial.println("gfx->begin() failed!");
  nessoBacklightOn();

  status("Wi-Fi...", SECRET_WIFI_SSID);
  WiFi.begin(SECRET_WIFI_SSID, SECRET_WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println(WiFi.localIP());

  status("NTP sync...", WiFi.localIP().toString().c_str());
  configTzTime(TIMEZONE, "pool.ntp.org", "time.google.com");
  while (time(nullptr) < 8 * 3600 * 2) { delay(500); Serial.print("."); }
  Serial.println();
}

void loop(void) {
  static int lastSec = -1;
  struct tm t;
  if (getLocalTime(&t, 100) && t.tm_sec != lastSec) {
    lastSec = t.tm_sec;
    draw_clock(t.tm_hour, t.tm_min, t.tm_sec, "NTP  Pacific");
  }
}
