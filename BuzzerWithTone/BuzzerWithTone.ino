// BuzzerWithTone for the Nesso N1: port of the reTerminal E1002 "BuzzerWithTone" sketch.
//
// Plays the Imperial March (Darth Vader theme) on the passive buzzer (BEEP_PIN, GPIO 11).
// The screen shows a progress bar through the score and the current note frequency.
//   KEY1 = restart the march, KEY2 = stop / resume
//
// Melody data adapted from https://github.com/robsoncouto/arduino-songs
// by Robson Couto, 2019 (found in RadioLib AFSK_Imperial_March example).
//
// Score format: pairs of (frequency_Hz, duration_divisor).
//   Divisor > 0  ->  whole_note / divisor  (e.g. 4 = quarter note)
//   Divisor < 0  ->  dotted note = (whole_note / abs(divisor)) * 1.5
//   Frequency 0  ->  rest
#include <Arduino_Nesso_N1.h>

NessoDisplay display;

// ===== Imperial March melody ================================================
// Format: {freq_hz, divisor}  — pairs, so melody length must be even.
// Negative divisor = dotted note (duration * 1.5).
// 0 frequency = rest.
static const int kMelody[] = {
    // Darth Vader theme (Imperial March) — Star Wars
    // Source: https://musescore.com/user/202909/scores/1141521 (tenor sax part)
    // Adapted from https://github.com/robsoncouto/arduino-songs

    440,-4, 440,-4, 440,16, 440,16, 440,16, 440,16, 349,8,  0,8,
    440,-4, 440,-4, 440,16, 440,16, 440,16, 440,16, 349,8,  0,8,
    440,4,  440,4,  440,4,  349,-8, 523,16,

    440,4,  349,-8, 523,16, 440,2,
    659,4,  659,4,  659,4,  698,-8, 523,16,
    440,4,  349,-8, 523,16, 440,2,

    880,4,  440,-8, 440,16, 880,4,  831,-8, 784,16,
    622,16, 587,16, 622,8,  0,8,    440,8,  622,4,  587,-8, 554,16,

    523,16, 494,16, 523,16, 0,8,    349,8,  415,4,  349,-8, 440,-16,
    523,4,  440,-8, 523,16, 659,2,

    880,4,  440,-8, 440,16, 880,4,  831,-8, 784,16,
    622,16, 587,16, 622,8,  0,8,    440,8,  622,4,  587,-8, 554,16,

    523,16, 494,16, 523,16, 0,8,    349,8,  415,4,  349,-8, 440,-16,
    440,4,  349,-8, 523,16, 440,2,
};
static const int kMelodyLen = sizeof(kMelody) / sizeof(kMelody[0]);

// BPM 120 → whole note = 60000*4/120 = 2000 ms
static const int kWholeDurationMs = 2000;

// =============================================================================
// Screen
// =============================================================================

static void drawTitle() {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_YELLOW, TFT_BLACK);
  display.setTextSize(2);
  display.setCursor(10, 12);
  display.print("Imperial March");
  display.setTextSize(1);
  display.setTextColor(TFT_DARKGREY, TFT_BLACK);
  display.setCursor(10, 118);
  display.print("KEY1 restart   KEY2 stop/resume");
}

static void drawProgress(int noteIndex, int freq) {
  const int x = 10, y = 60, w = 220, h = 14;
  int filled = (long)w * noteIndex / kMelodyLen;
  display.drawRect(x, y, w, h, TFT_WHITE);
  display.fillRect(x + 1, y + 1, filled, h - 2, TFT_RED);
  display.fillRect(x + 1 + filled, y + 1, w - 2 - filled, h - 2, TFT_BLACK);

  display.setTextSize(2);
  display.setTextColor(TFT_CYAN, TFT_BLACK);
  display.setCursor(10, 85);
  if (freq > 0) display.printf("%4d Hz   ", freq);
  else display.print("  rest    ");
}

static bool pressed(ExpanderPin &pin) {
  if (digitalRead(pin) != LOW) return false;
  delay(20);
  while (digitalRead(pin) == LOW) delay(10);  // wait for release
  return true;
}

// =============================================================================
// Score player
// =============================================================================

// Returns false if KEY1 asked to restart.
static bool playImperialMarch() {
  bool paused = false;
  for (int i = 0; i < kMelodyLen; i += 2) {
    int freq    = kMelody[i];
    int divisor = kMelody[i + 1];

    int durationMs;
    if (divisor > 0) {
      durationMs = kWholeDurationMs / divisor;
    } else {
      // Dotted note: regular duration * 1.5
      durationMs = (kWholeDurationMs / (-divisor)) * 3 / 2;
    }

    // Play for 90 % of the duration, then silence for 10 % to articulate.
    int soundMs = durationMs * 9 / 10;
    int gapMs   = durationMs - soundMs;

    drawProgress(i, freq);
    if (freq > 0) {
      tone(BEEP_PIN, freq, soundMs);
    }
    delay(soundMs);
    noTone(BEEP_PIN);
    delay(gapMs);

    if (pressed(KEY1)) return false;
    if (pressed(KEY2)) {
      paused = true;
      display.setTextSize(2);
      display.setTextColor(TFT_ORANGE, TFT_BLACK);
      display.setCursor(10, 85);
      display.print("paused    ");
      while (paused) {
        if (pressed(KEY2)) paused = false;
        if (pressed(KEY1)) return false;
        delay(10);
      }
    }
  }
  return true;
}

// =============================================================================
// setup / loop
// =============================================================================

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  Serial.println("\n[Nesso N1] BuzzerWithTone - Imperial March");
}

void loop() {
  drawTitle();
  Serial.println("[buzz] Playing Imperial March ...");
  bool finished = playImperialMarch();
  noTone(BEEP_PIN);
  if (finished) {
    drawProgress(kMelodyLen, 0);
    Serial.println("[buzz] Done. Pausing 3 s.");
    delay(3000);
  } else {
    Serial.println("[buzz] Restarted by KEY1.");
  }
}
