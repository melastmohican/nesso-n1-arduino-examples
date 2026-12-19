/*
 * Asteroids for the Nesso N1
 *
 * Controls
 *   Tilt left / right  rotate the ship (tilt is measured against the pose you hold at start)
 *   KEY1               thrust
 *   KEY2               fire
 *   Any key on the game-over screen starts a new game. Hold both keys during play to recalibrate.
 */
#include <Arduino_Nesso_N1.h>
#include <math.h>

NessoDisplay display;
LGFX_Sprite canvas(&display);

const int W = 240, H = 135;
const float DEAD_ZONE = 0.08f;       // g
const float FULL_TILT = 0.50f;       // g for the fastest rotation
const float TURN_MAX = 0.16f;        // rad per frame at full tilt
const float THRUST = 0.16f;
const float DRAG = 0.992f;
const float MAX_SPEED = 3.6f;
const int FRAME_MS = 33;

// ---- Objects ---------------------------------------------------------------------------------
struct Ship { float x, y, vx, vy, a; bool alive; int invuln; int respawnWait; bool thrusting; } ship;
struct Bullet { float x, y, vx, vy; int life; };
struct Rock { float x, y, vx, vy, a, spin; uint8_t size; uint8_t v[10]; bool on; };

const int MAX_BULLETS = 4, MAX_ROCKS = 28, VERTS = 10;
Bullet bullets[MAX_BULLETS];
Rock rocks[MAX_ROCKS];
const float rockR[4] = {0, 4.5f, 8.5f, 15.0f};          // radius by size 1..3
const int rockScore[4] = {0, 100, 50, 20};

int score = 0, lives = 3, level = 0, fireCooldown = 0;
float refAy = 0;
bool gameOver = false;
unsigned long overSince = 0;

// ---- Helpers ---------------------------------------------------------------------------------
static float wrapX(float x) { return x < 0 ? x + W : (x >= W ? x - W : x); }
static float wrapY(float y) { return y < 0 ? y + H : (y >= H ? y - H : y); }
static float rnd(float lo, float hi) { return lo + (hi - lo) * (random(10000) / 10000.0f); }

static float dist(float x1, float y1, float x2, float y2) {   // shortest distance on the wrapped screen
  float dx = fabsf(x1 - x2), dy = fabsf(y1 - y2);
  if (dx > W / 2) dx = W - dx;
  if (dy > H / 2) dy = H - dy;
  return sqrtf(dx * dx + dy * dy);
}

bool tiltRead(float &ay) {
  float x, y, z;
  if (!IMU.accelerationAvailable()) return false;
  IMU.readAcceleration(x, y, z);
  ay = y;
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
    char b[40];
    snprintf(b, sizeof(b), "Hold it how you'll play: %d", i);
    message("Get ready", b);
    delay(1000);
  }
  message("Calibrating", "Keep still...");
  float s = 0; int n = 0;
  unsigned long t = millis();
  while (millis() - t < 2000) {
    float ay;
    if (tiltRead(ay)) { s += ay; n++; }
    delay(2);
  }
  if (n) refAy = s / n;
  Serial.printf("Reference ay = %.3f g\n", refAy);
}

// ---- Rocks -----------------------------------------------------------------------------------
Rock *spawnRock(float x, float y, uint8_t size, float speed) {
  for (Rock &r : rocks) {
    if (r.on) continue;
    r.on = true; r.size = size; r.x = x; r.y = y;
    float d = rnd(0, 2 * PI);
    r.vx = cosf(d) * speed; r.vy = sinf(d) * speed;
    r.a = rnd(0, 2 * PI); r.spin = rnd(-0.05f, 0.05f);
    for (int i = 0; i < VERTS; i++) r.v[i] = random(70, 126);   // radius jitter in % (70..125)
    return &r;
  }
  return nullptr;
}

void startLevel() {
  level++;
  int n = min(3 + level, 8);
  for (int i = 0; i < n; i++) {
    float x, y;
    do { x = rnd(0, W); y = rnd(0, H); } while (dist(x, y, W / 2, H / 2) < 60);
    spawnRock(x, y, 3, rnd(0.3f, 0.6f + 0.1f * level));
  }
}

bool rocksLeft() { for (Rock &r : rocks) if (r.on) return true; return false; }

// ---- Ship ------------------------------------------------------------------------------------
bool spawnClear() {                       // no rock close to the centre, or about to reach it
  for (Rock &r : rocks) {
    if (!r.on) continue;
    float safe = rockR[r.size] + 28;
    if (dist(r.x, r.y, W / 2, H / 2) < safe) return false;
    // Look 20 frames ahead
    if (dist(wrapX(r.x + r.vx * 20), wrapY(r.y + r.vy * 20), W / 2, H / 2) < safe) return false;
  }
  return true;
}

void respawn() {
  ship.x = W / 2; ship.y = H / 2; ship.vx = ship.vy = 0; ship.a = -PI / 2;
  ship.alive = true; ship.invuln = 90; ship.thrusting = false;
}

void newGame() {
  for (Rock &r : rocks) r.on = false;
  for (Bullet &b : bullets) b.life = 0;
  score = 0; lives = 3; level = 0; gameOver = false;
  startLevel();
  respawn();
}

void killShip() {
  ship.alive = false;
  ship.respawnWait = 45;
  lives--;
  Serial.printf("Ship destroyed, %d lives left, score %d\n", lives, score);
  if (lives <= 0) { gameOver = true; overSince = millis(); }
}

void breakRock(Rock &r) {
  score += rockScore[r.size];
  uint8_t s = r.size;
  float x = r.x, y = r.y;
  r.on = false;
  if (s > 1) {
    for (int i = 0; i < 2; i++) spawnRock(x, y, s - 1, rnd(0.6f, 1.3f));
  }
}

// ---- Update ----------------------------------------------------------------------------------
void update() {
  bool k1 = digitalRead(KEY1) == LOW, k2 = digitalRead(KEY2) == LOW;

  if (ship.alive) {
    float ay;
    if (tiltRead(ay)) {
      float t = ay - refAy;
      if (fabsf(t) > DEAD_ZONE) ship.a += constrain(t / FULL_TILT, -1.0f, 1.0f) * TURN_MAX;
    }
    ship.thrusting = k1;
    if (k1) {
      ship.vx += cosf(ship.a) * THRUST;
      ship.vy += sinf(ship.a) * THRUST;
    }
    ship.vx *= DRAG; ship.vy *= DRAG;
    float sp = sqrtf(ship.vx * ship.vx + ship.vy * ship.vy);
    if (sp > MAX_SPEED) { ship.vx *= MAX_SPEED / sp; ship.vy *= MAX_SPEED / sp; }
    ship.x = wrapX(ship.x + ship.vx);
    ship.y = wrapY(ship.y + ship.vy);

    if (fireCooldown > 0) fireCooldown--;
    if (k2 && fireCooldown == 0) {
      for (Bullet &b : bullets) {
        if (b.life > 0) continue;
        b.x = ship.x + cosf(ship.a) * 8; b.y = ship.y + sinf(ship.a) * 8;
        b.vx = cosf(ship.a) * 5 + ship.vx * 0.5f; b.vy = sinf(ship.a) * 5 + ship.vy * 0.5f;
        b.life = 38;
        fireCooldown = 8;
        break;
      }
    }
    if (ship.invuln > 0) ship.invuln--;
  } else if (!gameOver) {
    // Wait out the explosion pause, then respawn only when the centre is clear of rocks
    if (ship.respawnWait > 0) ship.respawnWait--;
    else if (spawnClear()) respawn();
  }

  for (Bullet &b : bullets) {
    if (b.life <= 0) continue;
    b.x = wrapX(b.x + b.vx); b.y = wrapY(b.y + b.vy);
    b.life--;
  }

  for (Rock &r : rocks) {
    if (!r.on) continue;
    r.x = wrapX(r.x + r.vx); r.y = wrapY(r.y + r.vy);
    r.a += r.spin;
  }

  // Bullet hits
  for (Bullet &b : bullets) {
    if (b.life <= 0) continue;
    for (Rock &r : rocks) {
      if (r.on && dist(b.x, b.y, r.x, r.y) < rockR[r.size]) {
        b.life = 0;
        breakRock(r);
        break;
      }
    }
  }

  // Ship hits (not while invulnerable; invulnerability lasts at least 90 frames and until nothing is close)
  if (ship.alive) {
    bool danger = false;
    for (Rock &r : rocks) {
      if (r.on && dist(r.x, r.y, ship.x, ship.y) < rockR[r.size] + 4) {
        if (ship.invuln > 0) danger = true;
        else { killShip(); break; }
      }
    }
    if (ship.alive && danger) ship.invuln = 1;   // keep protection while a rock overlaps, until it clears
  }

  if (!gameOver && !rocksLeft()) startLevel();
}

// ---- Drawing ---------------------------------------------------------------------------------
void drawRock(const Rock &r) {
  float R = rockR[r.size];
  int px = 0, py = 0;
  for (int i = 0; i <= VERTS; i++) {
    int k = i % VERTS;
    float ang = r.a + 2 * PI * k / VERTS;
    float rr = R * r.v[k] / 100.0f;
    int x = (int)(r.x + cosf(ang) * rr), y = (int)(r.y + sinf(ang) * rr);
    if (i > 0) canvas.drawLine(px, py, x, y, TFT_WHITE);
    px = x; py = y;
  }
}

void drawShip() {
  if (!ship.alive) return;
  if (ship.invuln > 0 && (millis() / 120) % 2) return;     // blink while protected
  float c = cosf(ship.a), s = sinf(ship.a);
  auto pt = [&](float fx, float fy, int &x, int &y) {
    x = (int)(ship.x + fx * c - fy * s); y = (int)(ship.y + fx * s + fy * c);
  };
  int nx, ny, lx, ly, rx, ry, bx, by;
  pt(8, 0, nx, ny); pt(-6, -5, lx, ly); pt(-6, 5, rx, ry); pt(-3, 0, bx, by);
  canvas.drawLine(nx, ny, lx, ly, TFT_CYAN);
  canvas.drawLine(nx, ny, rx, ry, TFT_CYAN);
  canvas.drawLine(lx, ly, bx, by, TFT_CYAN);
  canvas.drawLine(rx, ry, bx, by, TFT_CYAN);
  if (ship.thrusting) {                                    // engine flame, flickers
    int fx2, fy2, f1x, f1y, f2x, f2y;
    pt(-5 - random(4, 9), 0, fx2, fy2); pt(-4, -2, f1x, f1y); pt(-4, 2, f2x, f2y);
    canvas.drawLine(f1x, f1y, fx2, fy2, TFT_ORANGE);
    canvas.drawLine(f2x, f2y, fx2, fy2, TFT_YELLOW);
  }
}

void draw() {
  canvas.fillSprite(TFT_BLACK);
  for (Rock &r : rocks) if (r.on) drawRock(r);
  for (Bullet &b : bullets) if (b.life > 0) canvas.fillRect((int)b.x - 1, (int)b.y - 1, 2, 2, TFT_YELLOW);
  drawShip();

  canvas.setTextSize(1);
  canvas.setTextColor(TFT_GREEN, TFT_BLACK);
  canvas.setCursor(2, 2);
  canvas.printf("%d", score);
  canvas.setCursor(W - 40, 2);
  canvas.printf("Lv %d", level);
  for (int i = 0; i < lives; i++) canvas.fillTriangle(2 + i * 9, 20, 6 + i * 9, 12, 10 + i * 9, 20, TFT_CYAN);

  if (gameOver) {
    canvas.setTextSize(2);
    canvas.setTextColor(TFT_RED, TFT_BLACK);
    canvas.setCursor(54, 48);
    canvas.print("GAME OVER");
    canvas.setTextSize(1);
    canvas.setTextColor(TFT_WHITE, TFT_BLACK);
    canvas.setCursor(60, 74);
    canvas.printf("Score %d - press a key", score);
  }
  canvas.pushSprite(0, 0);
}

// ---- Main ------------------------------------------------------------------------------------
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
  unsigned long t0 = millis();
  bool k1 = digitalRead(KEY1) == LOW, k2 = digitalRead(KEY2) == LOW;

  if (gameOver) {
    if (millis() - overSince > 1500 && (k1 || k2)) {
      while (digitalRead(KEY1) == LOW || digitalRead(KEY2) == LOW) delay(10);
      newGame();
    }
    update();                     // rocks keep drifting behind the message
  } else if (k1 && k2) {
    while (digitalRead(KEY1) == LOW || digitalRead(KEY2) == LOW) delay(10);
    calibrate();
  } else {
    update();
  }
  draw();

  long wait = FRAME_MS - (long)(millis() - t0);
  if (wait > 0) delay(wait);
}
