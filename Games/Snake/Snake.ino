/*
 * Snake for the Nesso N1, steered by tilting the board (BMI270).
 *
 * Play: tilt the board toward where the snake should go. Hit a wall or yourself and it's game over.
 * KEY1 = recalibrate and restart.
 */
#include <Arduino_Nesso_N1.h>
#include <math.h>

NessoDisplay display;
LGFX_Sprite canvas(&display);

const int W = 240, H = 135;
const int CELL = 5;
const int TOP = 10;                         // score strip height
const int COLS = W / CELL;                  // 48
const int ROWS = (H - TOP) / CELL;          // 25
const int MAXLEN = COLS * ROWS;

const float DEAD_ZONE = 0.20f;              // g of tilt before the snake turns

int sx[MAXLEN], sy[MAXLEN];                 // snake body, head at index 0
int len, dirX, dirY;                        // current direction
int foodX, foodY, score, stepMs;
float refAx = 0, refAy = 0;                 // resting pose
unsigned long lastStep = 0;

bool readTilt(float &ax, float &ay) {
  float x, y, z;
  if (!IMU.accelerationAvailable()) return false;
  IMU.readAcceleration(x, y, z);
  ax = x; ay = y;
  return true;
}

void message(const char *l1, const char *l2, uint16_t c = TFT_WHITE) {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(c, TFT_BLACK);
  display.setTextSize(2);
  display.setCursor(10, 40);
  display.print(l1);
  display.setTextSize(1);
  display.setTextColor(TFT_GREEN, TFT_BLACK);
  display.setCursor(10, 80);
  display.print(l2);
}

void calibrate() {
  for (int i = 3; i > 0; i--) {
    char b[32];
    snprintf(b, sizeof(b), "Hold it how you'll play: %d", i);
    message("Get ready", b);
    delay(1000);
  }
  message("Calibrating", "Keep still...");
  float sax = 0, say = 0;
  int n = 0;
  unsigned long start = millis();
  while (millis() - start < 2000) {
    float ax, ay;
    if (readTilt(ax, ay)) { sax += ax; say += ay; n++; }
    delay(2);
  }
  if (n > 0) { refAx = sax / n; refAy = say / n; }
  Serial.printf("Reference pose: ax=%.3f ay=%.3f g (%d samples)\n", refAx, refAy, n);
}

bool onSnake(int x, int y, int from = 0) {
  for (int i = from; i < len; i++) if (sx[i] == x && sy[i] == y) return true;
  return false;
}

void placeFood() {
  do {
    foodX = random(COLS);
    foodY = random(ROWS);
  } while (onSnake(foodX, foodY));
}

void newGame() {
  len = 3;
  for (int i = 0; i < len; i++) { sx[i] = COLS / 2 - i; sy[i] = ROWS / 2; }
  dirX = 1; dirY = 0;
  score = 0;
  stepMs = 140;
  placeFood();
  lastStep = millis();
}

void draw() {
  canvas.fillSprite(TFT_BLACK);
  canvas.drawRect(0, TOP, W, H - TOP, TFT_DARKGREY);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_YELLOW, TFT_BLACK);
  canvas.setCursor(2, 1);
  canvas.printf("Score %d", score);
  canvas.setTextColor(TFT_DARKGREY, TFT_BLACK);
  canvas.setCursor(130, 1);
  canvas.print("tilt to steer, KEY1 reset");

  canvas.fillRect(foodX * CELL, TOP + foodY * CELL, CELL, CELL, TFT_RED);
  for (int i = len - 1; i >= 0; i--) {
    uint16_t c = (i == 0) ? TFT_WHITE : TFT_GREEN;
    canvas.fillRect(sx[i] * CELL, TOP + sy[i] * CELL, CELL - 1, CELL - 1, c);
  }
  canvas.pushSprite(0, 0);
}

// Pick a new direction from the tilt, never reversing straight into the neck
void steer() {
  float ax, ay;
  if (!readTilt(ax, ay)) return;
  float tx = ay - refAy;        // screen x follows ay (same mapping as the IMUAdvanced bubble)
  float ty = -(ax - refAx);     // screen y follows -ax
  int nx = 0, ny = 0;
  if (fabsf(tx) >= fabsf(ty)) { if (fabsf(tx) > DEAD_ZONE) nx = tx > 0 ? 1 : -1; }
  else                        { if (fabsf(ty) > DEAD_ZONE) ny = ty > 0 ? 1 : -1; }
  if ((nx || ny) && !(nx == -dirX && ny == -dirY)) { dirX = nx; dirY = ny; }
}

bool step() {
  int nx = sx[0] + dirX, ny = sy[0] + dirY;
  if (nx < 0 || nx >= COLS || ny < 0 || ny >= ROWS) return false;   // wall
  bool eat = (nx == foodX && ny == foodY);
  int newLen = eat ? min(len + 1, MAXLEN) : len;
  if (onSnake(nx, ny, 0) && !(!eat && nx == sx[len - 1] && ny == sy[len - 1])) return false;  // itself
  for (int i = newLen - 1; i > 0; i--) { sx[i] = sx[i - 1]; sy[i] = sy[i - 1]; }
  sx[0] = nx; sy[0] = ny;
  len = newLen;
  if (eat) {
    score++;
    stepMs = max(60, stepMs - 4);
    placeFood();
  }
  return true;
}

void gameOver() {
  char b[32];
  snprintf(b, sizeof(b), "Score %d", score);
  message("Game over", b, TFT_RED);
  Serial.printf("Game over, score %d\n", score);
  unsigned long t = millis();
  while (millis() - t < 3000 && digitalRead(KEY1) != LOW) delay(20);
  newGame();
}

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  canvas.setColorDepth(16);
  canvas.createSprite(W, H);
  randomSeed(esp_random());

  if (!IMU.begin()) {
    Serial.println("Error initializing IMU!");
    message("IMU init failed", "Check the board", TFT_RED);
    while (1) delay(1000);
  }
  calibrate();
  newGame();
}

void loop() {
  steer();
  if (millis() - lastStep >= (unsigned long)stepMs) {
    lastStep = millis();
    if (!step()) gameOver();
    draw();
  }
  if (digitalRead(KEY1) == LOW) {
    while (digitalRead(KEY1) == LOW) delay(10);
    calibrate();
    newGame();
  }
  delay(2);
}
