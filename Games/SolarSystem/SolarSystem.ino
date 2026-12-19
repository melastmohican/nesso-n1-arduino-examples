/*
 * Solar System for the Nesso N1
 * Derived from the sketches in the Arduino forum thread
 * "My first rendez-vous with Arduino Nesso N1 running AI code" (xfpd, qubits-us):
 * https://forum.arduino.cc/t/my-first-rendez-vous-with-arduino-nesso-n1-running-ai-code/1426773
 *
 * Changes compared with the thread:
 *  - Draws into a full-screen sprite and pushes it once per frame, so the screen does not flicker
 *    (the sprite is 240x135x2 bytes = 63 KB, which fits in the C6's RAM without PSRAM).
 *  - Orbit periods are the real ones, so Pluto takes about 248 Earth years per orbit
 *    (the thread noted the first version had Pluto's timing wrong).
 *  - Orbits are ellipses stretched to the 240x135 landscape screen, drawn as faint rings.
 *  - Angles come from millis(), so the speed does not depend on how long a frame takes.
 */
#include <Arduino_Nesso_N1.h>

NessoDisplay display;
LGFX_Sprite canvas(&display);

const int W = 240, H = 135;
const int CX = W / 2, CY = H / 2;
const float EARTH_YEAR_MS = 6000.0f;      // one Earth year of simulated time = 6 s of real time

struct Planet {
  const char *name;
  float periodYears;   // orbital period in Earth years
  int   ry;            // vertical orbit radius in pixels (horizontal radius is ry * STRETCH)
  int   size;          // dot radius
  uint16_t color;
  float phase;         // starting angle, so the planets do not all line up
};

const float STRETCH = 1.7f;
Planet planets[] = {
  {"Mer",   0.241f,  9, 1, 0, 0.0f},
  {"Ven",   0.615f, 15, 2, 0, 1.0f},
  {"Ear",   1.000f, 22, 2, 0, 2.0f},
  {"Mar",   1.881f, 29, 2, 0, 3.0f},
  {"Jup",  11.86f,  38, 4, 0, 4.0f},
  {"Sat",  29.46f,  46, 3, 0, 5.0f},
  {"Ura",  84.01f,  54, 3, 0, 0.5f},
  {"Nep", 164.8f,   60, 3, 0, 1.5f},
  {"Plu", 247.9f,   65, 1, 0, 2.5f},
};
const int N = sizeof(planets) / sizeof(planets[0]);

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  canvas.setColorDepth(16);
  canvas.createSprite(W, H);

  planets[0].color = display.color565(170, 170, 170);  // Mercury, grey
  planets[1].color = display.color565(230, 190, 110);  // Venus, pale orange
  planets[2].color = display.color565( 60, 130, 255);  // Earth, blue
  planets[3].color = display.color565(230,  80,  50);  // Mars, red
  planets[4].color = display.color565(215, 160, 110);  // Jupiter, tan
  planets[5].color = display.color565(230, 210, 140);  // Saturn, gold
  planets[6].color = display.color565(120, 220, 230);  // Uranus, cyan
  planets[7].color = display.color565( 70,  90, 230);  // Neptune, deep blue
  planets[8].color = display.color565(200, 180, 160);  // Pluto, beige
}

void loop() {
  float t = millis() / EARTH_YEAR_MS;          // simulated Earth years elapsed
  uint16_t ring = display.color565(40, 40, 50);

  canvas.fillSprite(TFT_BLACK);

  // Orbit rings
  for (int i = 0; i < N; i++) {
    canvas.drawEllipse(CX, CY, (int)(planets[i].ry * STRETCH), planets[i].ry, ring);
  }

  // Sun
  canvas.fillCircle(CX, CY, 6, TFT_YELLOW);
  canvas.fillCircle(CX, CY, 4, display.color565(255, 200, 40));

  // Planets and labels
  canvas.setTextSize(1);
  for (int i = 0; i < N; i++) {
    const Planet &p = planets[i];
    float a = p.phase + 2.0f * PI * t / p.periodYears;
    int x = CX + (int)(cosf(a) * p.ry * STRETCH);
    int y = CY + (int)(sinf(a) * p.ry);
    canvas.fillCircle(x, y, p.size, p.color);
    if (i == 5) canvas.drawEllipse(x, y, p.size + 3, 1, p.color);   // Saturn's ring
    canvas.setTextColor(p.color, TFT_BLACK);
    canvas.setCursor(x + p.size + 3, y - 3);
    canvas.print(p.name);
  }

  canvas.pushSprite(0, 0);
  delay(30);
}
