// Buzzer demo for the Nesso N1: port of the reTerminal E1002 "Buzzer" sketch.
// Passive buzzer on BEEP_PIN (GPIO 11), driven with tone() (LEDC PWM, non-blocking square wave).
// Three patterns in a loop: ascending chime, double beep, alert sweep.
// The screen shows which pattern is playing and the current frequency.
#include <Arduino_Nesso_N1.h>

NessoDisplay display;

static void showPattern(const char *name) {
  display.fillScreen(TFT_BLACK);
  display.setTextColor(TFT_YELLOW, TFT_BLACK);
  display.setTextSize(2);
  display.setCursor(10, 20);
  display.print("Buzzer");
  display.setTextColor(TFT_WHITE, TFT_BLACK);
  display.setCursor(10, 60);
  display.print(name);
}

static void showFreq(uint32_t freqHz) {
  display.setTextColor(TFT_CYAN, TFT_BLACK);
  display.setTextSize(2);
  display.setCursor(10, 100);
  display.printf("%5u Hz   ", (unsigned)freqHz);
}

// Play a tone at the given frequency for the given duration.
static void beep(uint32_t freqHz, uint32_t durationMs) {
  showFreq(freqHz);
  tone(BEEP_PIN, freqHz, durationMs);
  delay(durationMs);
  noTone(BEEP_PIN);
}

void setup() {
  Serial.begin(115200);
  display.begin();
  display.setRotation(1);
  Serial.println("\n[Nesso N1] Buzzer demo");
}

void loop() {
  // ---- Boot chime: ascending three-note sequence ----
  Serial.println("[buzz] Ascending chime");
  showPattern("Ascending chime");
  beep(440, 200); delay(50);   // A4
  beep(550, 200); delay(50);   // C#5
  beep(660, 300); delay(300);  // E5

  // ---- Short double-beep ----
  Serial.println("[buzz] Double beep");
  showPattern("Double beep");
  beep(1000, 100); delay(100);
  beep(1000, 100); delay(500);

  // ---- Alert: fast low-high sweep ----
  Serial.println("[buzz] Alert sweep");
  showPattern("Alert sweep");
  for (int f = 500; f <= 1500; f += 50) {
    showFreq(f);
    tone(BEEP_PIN, f);
    delay(20);
  }
  noTone(BEEP_PIN);
  delay(1000);
}
