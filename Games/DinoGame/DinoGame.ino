/*
 * Chrome Dino Game ("T-Rex Runner") for the Nesso N1
 * A small clone of the offline game in Google Chrome. Sprites are cut from Chromium's 1x offline sprite sheet
 * (BSD-licensed Chromium source, components/neterror/resources/images/default_100_percent/offline/100-offline-sprite.png,
 * game logic in components/neterror/resources/offline.js):
 * https://chromium.googlesource.com/chromium/src/+/main/components/neterror/resources/
 *
 * How it plays:
 *  - KEY1 or KEY2 jumps over the cactus. Score is 10 per cactus and the game speeds up every 100 points.
 *  - Real Chrome sprites: 44x43 dino with two running frames, a standing frame for the jump, the crashed
 *    frame on game over, and the small cactus. Chrome's #535353 grey on white.
 *  - Drawn into a 240x135 sprite and pushed once per frame. Fixed-point physics (positions x100) stepped
 *    at about 60 per second, independent of drawing time. The gap after each cactus is random.
 *
 * Simplified compared with Chrome: no large cactus, pterodactyl, clouds or day/night cycle, and gravity and
 * jump force are tuned for this small screen, not copied from Chrome's physics.
 *
 * (Started as a port of a Raspberry Pi Pico 2 Rust example with a 16x16 hand-drawn dino.)
 */
#include <Arduino_Nesso_N1.h>

NessoDisplay display;
LGFX_Sprite canvas(&display);

// ---- Game constants (fixed point, x100) -------------------------------------------------------
const int DINO_W = 44, DINO_H = 43;
const int CACTUS_W = 17, CACTUS_H = 33;
const int SCREEN_W = 240, SCREEN_H = 135;
const int GROUND_Y = 118;               // bottom of the dino's feet
const int DINO_X = 30;
const int SCALE = 100;
const int GRAVITY = 10;                 // 0.10 px/frame^2
const int JUMP_FORCE = -375;            // -3.75 px/frame, apex about 70 px
const int INITIAL_SPEED = 120;          // 1.2 px/frame
const int SPEED_STEP = 30;
const int MAX_SPEED = 600;
const int HIT_X = 7, HIT_Y = 5;         // dino collision box is inset by this much; the cactus by 3
const unsigned long STEP_MS = 16;       // about 60 steps per second

// Frames cut from Chromium's 1x offline sprite sheet (100-offline-sprite.png), one bit per pixel, MSB = leftmost
const uint64_t DINO_STAND[43] = {
  0x000000FFFF0ULL, 0x000000FFFF0ULL, 0x000003FFFFCULL, 0x000003CFFFCULL,
  0x000003CFFFCULL, 0x000003FFFFCULL, 0x000003FFFFCULL, 0x000003FFFFCULL,
  0x000003FFFFCULL, 0x000003FFFFCULL, 0x000003FFFFCULL, 0x000003FF000ULL,
  0x000003FF000ULL, 0x000003FFFC0ULL, 0x000003FFFC0ULL, 0x30000FFC000ULL,
  0x30000FFC000ULL, 0x30007FFC000ULL, 0x30007FFC000ULL, 0x3C03FFFFC00ULL,
  0x3C03FFFFC00ULL, 0x3F0FFFFCC00ULL, 0x3F0FFFFCC00ULL, 0x3FFFFFFC000ULL,
  0x3FFFFFFC000ULL, 0x3FFFFFFC000ULL, 0x3FFFFFFC000ULL, 0x0FFFFFFC000ULL,
  0x0FFFFFF0000ULL, 0x03FFFFF0000ULL, 0x03FFFFF0000ULL, 0x00FFFFC0000ULL,
  0x00FFFFC0000ULL, 0x003FFF00000ULL, 0x003FFF00000ULL, 0x000FCF00000ULL,
  0x000FCF00000ULL, 0x000F0300000ULL, 0x000F0300000ULL, 0x000C0300000ULL,
  0x000C0300000ULL, 0x000F03C0000ULL, 0x000F03C0000ULL,
};
const uint64_t DINO_RUN1[43] = {
  0x000000FFFF0ULL, 0x000000FFFF0ULL, 0x000003FFFFCULL, 0x000003CFFFCULL,
  0x000003CFFFCULL, 0x000003FFFFCULL, 0x000003FFFFCULL, 0x000003FFFFCULL,
  0x000003FFFFCULL, 0x000003FFFFCULL, 0x000003FFFFCULL, 0x000003FF000ULL,
  0x000003FF000ULL, 0x000003FFFC0ULL, 0x000003FFFC0ULL, 0x30000FFC000ULL,
  0x30000FFC000ULL, 0x30007FFC000ULL, 0x30007FFC000ULL, 0x3C03FFFFC00ULL,
  0x3C03FFFFC00ULL, 0x3F0FFFFCC00ULL, 0x3F0FFFFCC00ULL, 0x3FFFFFFC000ULL,
  0x3FFFFFFC000ULL, 0x3FFFFFFC000ULL, 0x3FFFFFFC000ULL, 0x0FFFFFFC000ULL,
  0x0FFFFFF0000ULL, 0x03FFFFF0000ULL, 0x03FFFFF0000ULL, 0x00FFFFC0000ULL,
  0x00FFFFC0000ULL, 0x003FFF00000ULL, 0x003FFF00000ULL, 0x000FC3E0000ULL,
  0x000FC3E0000ULL, 0x000F0000000ULL, 0x000F0000000ULL, 0x000C0000000ULL,
  0x000C0000000ULL, 0x000F0000000ULL, 0x000F0000000ULL,
};
const uint64_t DINO_RUN2[43] = {
  0x000000FFFF0ULL, 0x000000FFFF0ULL, 0x000003FFFFCULL, 0x000003CFFFCULL,
  0x000003CFFFCULL, 0x000003FFFFCULL, 0x000003FFFFCULL, 0x000003FFFFCULL,
  0x000003FFFFCULL, 0x000003FFFFCULL, 0x000003FFFFCULL, 0x000003FF000ULL,
  0x000003FF000ULL, 0x000003FFFC0ULL, 0x000003FFFC0ULL, 0x30000FFC000ULL,
  0x30000FFC000ULL, 0x30007FFC000ULL, 0x30007FFC000ULL, 0x3C03FFFFC00ULL,
  0x3C03FFFFC00ULL, 0x3F0FFFFCC00ULL, 0x3F0FFFFCC00ULL, 0x3FFFFFFC000ULL,
  0x3FFFFFFC000ULL, 0x3FFFFFFC000ULL, 0x3FFFFFFC000ULL, 0x0FFFFFFC000ULL,
  0x0FFFFFF0000ULL, 0x03FFFFF0000ULL, 0x03FFFFF0000ULL, 0x00FFFFC0000ULL,
  0x00FFFFC0000ULL, 0x003FFF00000ULL, 0x003FFF00000ULL, 0x000F0F00000ULL,
  0x000F0F00000ULL, 0x0003C300000ULL, 0x0003C300000ULL, 0x00000300000ULL,
  0x00000300000ULL, 0x000003C0000ULL, 0x000003C0000ULL,
};
const uint64_t DINO_DEAD[43] = {
  0x000000FFFF0ULL, 0x000000FFFF0ULL, 0x000003FFFFCULL, 0x000003C3FFCULL,
  0x000003DBFFCULL, 0x000003DBFFCULL, 0x000003C3FFCULL, 0x000003FFFFCULL,
  0x000003FFFFCULL, 0x000003FFFFCULL, 0x000003FFFFCULL, 0x000003FFFFCULL,
  0x000003FFFFCULL, 0x000003FFFC0ULL, 0x000003FFFC0ULL, 0x30000FFC000ULL,
  0x30000FFC000ULL, 0x30007FFC000ULL, 0x30007FFC000ULL, 0x3C03FFFFC00ULL,
  0x3C03FFFFC00ULL, 0x3F0FFFFCC00ULL, 0x3F0FFFFCC00ULL, 0x3FFFFFFC000ULL,
  0x3FFFFFFC000ULL, 0x3FFFFFFC000ULL, 0x3FFFFFFC000ULL, 0x0FFFFFFC000ULL,
  0x0FFFFFF0000ULL, 0x03FFFFF0000ULL, 0x03FFFFF0000ULL, 0x00FFFFC0000ULL,
  0x00FFFFC0000ULL, 0x003FFF00000ULL, 0x003FFF00000ULL, 0x000FCF00000ULL,
  0x000FCF00000ULL, 0x000F0300000ULL, 0x000F0300000ULL, 0x000C0300000ULL,
  0x000C0300000ULL, 0x000F03C0000ULL, 0x000F03C0000ULL,
};
const uint32_t CACTUS_SMALL[33] = {
  0x00380, 0x007C0, 0x007C0, 0x007C0,
  0x007C4, 0x007CE, 0x007CE, 0x007CE,
  0x047CE, 0x0E7CE, 0x0E7CE, 0x0E7CE,
  0x0E7CE, 0x0E7CE, 0x0E7CE, 0x0E7FE,
  0x0E7FC, 0x0E7F8, 0x0E7C0, 0x0FFC0,
  0x07FC0, 0x03FC0, 0x007C0, 0x007C0,
  0x007C0, 0x007C0, 0x007C0, 0x007C0,
  0x007C0, 0x007C0, 0x007C0, 0x007C0,
  0x007C0,
};

// ---- State ------------------------------------------------------------------------------------
int dinoY, dinoVelY, cactusX, speed, runFrame;
bool isJumping, gameOver;
uint32_t score, frameCount;
uint32_t best = 0;
unsigned long lastStep = 0;

void newGame() {
  dinoY = (GROUND_Y - DINO_H) * SCALE;
  dinoVelY = 0;
  isJumping = false;
  gameOver = false;
  score = 0;
  frameCount = 0;
  cactusX = SCREEN_W * SCALE;
  speed = INITIAL_SPEED;
  runFrame = 0;
}

void update(bool jumpPressed) {
  if (gameOver) return;

  if (jumpPressed && !isJumping) {
    isJumping = true;
    dinoVelY = JUMP_FORCE;
  }
  if (isJumping) {
    dinoVelY += GRAVITY;
    dinoY += dinoVelY;
    if (dinoY >= (GROUND_Y - DINO_H) * SCALE) {
      dinoY = (GROUND_Y - DINO_H) * SCALE;
      dinoVelY = 0;
      isJumping = false;
    }
  }

  cactusX -= speed;
  if (cactusX < -CACTUS_W * SCALE) {
    cactusX = (SCREEN_W + random(0, 100)) * SCALE;     // random gap before the next cactus
    score += 10;
    if (score % 100 == 0 && speed < MAX_SPEED) speed += SPEED_STEP;
  }

  // Collision (axis-aligned boxes, slightly inset)
  const int CI = 3;
  int dx = DINO_X + HIT_X, dy = dinoY / SCALE + HIT_Y;
  int dw = DINO_W - 2 * HIT_X, dh = DINO_H - 2 * HIT_Y;
  int cx = cactusX / SCALE + CI, cy = GROUND_Y - CACTUS_H + CI;
  int cw = CACTUS_W - 2 * CI, ch = CACTUS_H - 2 * CI;
  if (dx < cx + cw && dx + dw > cx && dy < cy + ch && dy + dh > cy) {
    gameOver = true;
    if (score > best) best = score;
    Serial.printf("Game over, score %u, best %u\n", (unsigned)score, (unsigned)best);
  }
  frameCount++;
}

// ---- Drawing ----------------------------------------------------------------------------------
// Draw a one-bit-per-pixel mask as horizontal runs (fast); MSB of each row is the leftmost pixel
template <typename T>
void drawMask(int x, int y, const T *rows, int w, int h, uint16_t color) {
  for (int r = 0; r < h; r++) {
    T bits = rows[r];
    int c = 0;
    while (c < w) {
      while (c < w && !((bits >> (w - 1 - c)) & 1)) c++;
      int start = c;
      while (c < w && ((bits >> (w - 1 - c)) & 1)) c++;
      if (c > start) canvas.drawFastHLine(x + start, y + r, c - start, color);
    }
  }
}

const uint16_t INK = 0x528A;   // Chrome's #535353 grey

void draw() {
  canvas.fillSprite(TFT_WHITE);

  canvas.drawFastHLine(0, GROUND_Y + 1, SCREEN_W, INK);

  const uint64_t *dino = gameOver ? DINO_DEAD : isJumping ? DINO_STAND : ((frameCount / 6) % 2 ? DINO_RUN2 : DINO_RUN1);
  drawMask<uint64_t>(DINO_X, dinoY / SCALE, dino, DINO_W, DINO_H, INK);
  drawMask<uint32_t>(cactusX / SCALE, GROUND_Y - CACTUS_H, CACTUS_SMALL, CACTUS_W, CACTUS_H, INK);

  canvas.setTextSize(2);
  canvas.setTextColor(TFT_BLACK, TFT_WHITE);
  canvas.setCursor(170, 6);
  canvas.printf("%u", (unsigned)score);
  canvas.setTextSize(1);
  canvas.setTextColor(TFT_DARKGREY, TFT_WHITE);
  canvas.setCursor(170, 26);
  canvas.printf("best %u", (unsigned)best);

  if (gameOver) {
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_RED, TFT_WHITE);
    canvas.setCursor(58, 40);
    canvas.print("GAME OVER");
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_BLACK, TFT_WHITE);
    canvas.setCursor(66, 62);
    canvas.print("press a key to retry");
  }
  canvas.pushSprite(0, 0);
}

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  canvas.setColorDepth(16);
  canvas.createSprite(SCREEN_W, SCREEN_H);
  randomSeed(esp_random());
  newGame();
  Serial.println("Dino Game started. KEY1 or KEY2 = jump.");
}

void loop() {
  bool pressed = (digitalRead(KEY1) == LOW) || (digitalRead(KEY2) == LOW);

  if (gameOver) {
    draw();
    if (pressed) {
      while (digitalRead(KEY1) == LOW || digitalRead(KEY2) == LOW) delay(10);
      delay(150);                                   // debounce
      newGame();
      lastStep = millis();
    }
    delay(20);
    return;
  }

  // Fixed-rate game steps (about 60 per second), drawing once per loop
  unsigned long now = millis();
  int steps = 0;
  while (now - lastStep >= STEP_MS && steps < 4) {
    update(pressed);
    lastStep += STEP_MS;
    steps++;
  }
  if (now - lastStep > 4 * STEP_MS) lastStep = now;   // fell far behind, do not catch up
  draw();
}
