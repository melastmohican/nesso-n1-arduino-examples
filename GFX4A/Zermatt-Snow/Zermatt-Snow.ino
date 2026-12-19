// Port of Waveshare GFX4A/Zermatt-Snow to the Nesso N1 (Arduino_GFX, ST7789 240x135).
// Snow sim from https://github.com/raphaelchampeimont/arduino_TFT_display_snow/
// Background: Zermatt_240x135.c (see Zermatt sketch). Snow grid is 60x34 cells of 4 px.
#include "Zermatt_240x135.c"
#define IMG_WIDTH 240
#define IMG_HEIGHT 135

#include <Arduino_Nesso_N1.h>  // expander pins (LCD_RESET, LCD_BACKLIGHT) only, not NessoDisplay
#include <Arduino_GFX_Library.h>

// Nesso N1: ST7789 240x135 on SPI. Reset/backlight live on the I/O expander.
Arduino_DataBus *bus = new Arduino_ESP32SPI(16 /* DC */, 17 /* CS */, 20 /* SCK */, 21 /* MOSI */, GFX_NOT_DEFINED);
Arduino_GFX *output_display = new Arduino_ST7789(
    bus, GFX_NOT_DEFINED /* RST */, 1 /* rotation */, true /* IPS */,
    135, 240, 52, 40, 53, 40);

// Full-screen in-RAM canvas (240x135x2 = 64 KB): draw off-screen, flush once per frame.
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

#define TFT_WHITE 0xffff
#define TFT_BLACK 0x0000

const int DISPLAY_WIDTH = IMG_WIDTH;
const int DISPLAY_HEIGHT = IMG_HEIGHT;

// "Physics" engine grid size
const int PHY_DISP_RATIO = 4; // Physical cell size in pixels
const int BITS_PER_CELL = 1;
const int CELLS_PER_BYTE = 8 / BITS_PER_CELL;
const int PHY_WIDTH = DISPLAY_WIDTH / PHY_DISP_RATIO;                              // 60 columns across top edge
const int PHY_HEIGHT = (DISPLAY_HEIGHT + PHY_DISP_RATIO - 1) / PHY_DISP_RATIO;     // 34 rows (last one is clipped)

const int GRID_TOTAL_CELLS = PHY_WIDTH * PHY_HEIGHT;
const int GRID_SIZE_BYTES = GRID_TOTAL_CELLS / CELLS_PER_BYTE;
byte grid[GRID_SIZE_BYTES];
int FLAKE_SIZE = PHY_DISP_RATIO;

const uint16_t SNOW_COLOR = RGB565_WHITE;

// Fall speed: one physics step per FALL_STEP_MS (the original ran a step every frame, ~41 ms here).
// Bigger = slower flakes. 90 ms is about 45% of the original speed.
#define FALL_STEP_MS 90
unsigned long lastStep = 0;

// To measure FPS
unsigned long loopSpeedCounter = 0;
unsigned long previousReportTime = millis();

// Pixel helpers (clipped to the screen)
inline void draw_ls_pixel(int lx, int ly, uint16_t color)
{
  if (lx >= 0 && lx < IMG_WIDTH && ly >= 0 && ly < IMG_HEIGHT)
  {
    gfx->writePixel(lx, ly, color);
  }
}

inline void draw_ls_vline(int lx, int ly, int len, uint16_t color)
{
  for (int i = 0; i < len; i++)
  {
    draw_ls_pixel(lx, ly + i, color);
  }
}

inline void draw_ls_hline(int lx, int ly, int len, uint16_t color)
{
  for (int i = 0; i < len; i++)
  {
    draw_ls_pixel(lx + i, ly, color);
  }
}

void draw_ls_line(int x0, int y0, int x1, int y1, uint16_t color)
{
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy, e2;
  for (;;)
  {
    draw_ls_pixel(x0, y0, color);
    if (x0 == x1 && y0 == y1) break;
    e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

byte getCellValue(int row, int col);
void setCellValueTo0(int row, int col);
void setCellValueTo1(int row, int col);
void renderFlake(int row, int col);
void renderVoid(int row, int col);

void setup()
{
  Serial.begin(115200);
  Serial.println("Arduino_GFX Zermatt Snow on Nesso N1");

  randomSeed(esp_random());

  nessoPanelOn();
  if (!gfx->begin())
  {
    Serial.println("gfx->begin() failed!");
  }
  nessoBacklightOn();

  // Draw the background image
  gfx->draw16bitRGBBitmap(0, 0, (uint16_t *)Zermat_240x135_map, IMG_WIDTH, IMG_HEIGHT);
  gfx->flush();

  Serial.print("Number of grid cells: ");
  Serial.println(GRID_TOTAL_CELLS);
  Serial.print("Size of grid in bytes: ");
  Serial.println(GRID_SIZE_BYTES);
  memset(grid, 0, GRID_SIZE_BYTES);
}

void loop()
{
  unsigned long now = millis();
  if (now - lastStep < FALL_STEP_MS)
  {
    delay(2);
    return;
  }
  lastStep = now;

  FLAKE_SIZE = PHY_DISP_RATIO;

  // Simulate falling snow from top row 0 down to bottom row PHY_HEIGHT-1
  for (int row = PHY_HEIGHT - 2; row >= 0; row--)
  {
    for (int col = 0; col < PHY_WIDTH; col++)
    {
      if (getCellValue(row, col) == 1)
      {
        int futureCol = random(col - 1, col + 2);
        if (futureCol >= 0 && futureCol < PHY_WIDTH && getCellValue(row + 1, futureCol) == 0)
        {
          setCellValueTo1(row + 1, futureCol);
        }
        setCellValueTo0(row, col);
      }
    }
  }

  // Create new snow at top row (sky, row 0)
  for (int col = 0; col < PHY_WIDTH; col++)
  {
    if (random(25) < 1)
    {
      setCellValueTo1(0, col);
    }
  }

  // Flush updated frame to display
  gfx->flush();

  delay(20);

  if (now >= previousReportTime + 1000)
  {
    Serial.print(loopSpeedCounter);
    Serial.println(" FPS");
    loopSpeedCounter = 0;
    previousReportTime = now;
  }

  loopSpeedCounter++;
}

byte getCellValue(int row, int col)
{
  int cellIndex = row * PHY_WIDTH + col;
  return (grid[cellIndex / CELLS_PER_BYTE] >> (cellIndex % CELLS_PER_BYTE)) & 1;
}

void setCellValueTo0(int row, int col)
{
  int cellIndex = row * PHY_WIDTH + col;
  grid[cellIndex / CELLS_PER_BYTE] &= ~(1 << (cellIndex % CELLS_PER_BYTE));
  renderVoid(row, col);
}

void setCellValueTo1(int row, int col)
{
  int cellIndex = row * PHY_WIDTH + col;
  grid[cellIndex / CELLS_PER_BYTE] |= 1 << (cellIndex % CELLS_PER_BYTE);
  renderFlake(row, col);
}

void renderFlake(int row, int col)
{
  int lx = col * PHY_DISP_RATIO;
  int ly = row * PHY_DISP_RATIO;

  if (random(2))
  {
    draw_ls_vline(lx + PHY_DISP_RATIO / 2, ly, FLAKE_SIZE - 1, SNOW_COLOR);
    draw_ls_hline(lx, ly + PHY_DISP_RATIO / 2, FLAKE_SIZE - 1, SNOW_COLOR);
  }
  else
  {
    draw_ls_line(lx, ly, lx + PHY_DISP_RATIO - 1, ly + FLAKE_SIZE - 1, SNOW_COLOR);
    draw_ls_line(lx, ly + PHY_DISP_RATIO - 1, lx + FLAKE_SIZE - 1, ly, SNOW_COLOR);
  }
}

void renderVoid(int row, int col)
{
  int lx = col * FLAKE_SIZE;
  int ly = row * FLAKE_SIZE;

  const uint16_t *map16 = (const uint16_t *)Zermat_240x135_map;

  for (int dy = 0; dy < FLAKE_SIZE; dy++)
  {
    for (int dx = 0; dx < FLAKE_SIZE; dx++)
    {
      int img_x = lx + dx;
      int img_y = ly + dy;
      if (img_x < IMG_WIDTH && img_y < IMG_HEIGHT)
      {
        uint16_t c = map16[img_y * IMG_WIDTH + img_x];
        draw_ls_pixel(img_x, img_y, c);
      }
    }
  }
}
