#include <Arduino.h>
#include "config.h"
#include "sound.h"

// ---- Simple SFX beep (blocking, short) ----

void initSound() {
  pinMode(BUZZER_PIN, OUTPUT);
}

void playBeep(int freq, int durationMs) {
  tone(BUZZER_PIN, freq);
  delay(durationMs);
  noTone(BUZZER_PIN);
}

// ---- Background music (non-blocking) ----

static const int melody[] = {
  880, 988, 1047, 0,
  880, 988, 1175, 0
};

static const int noteDurations[] = {
  160, 160, 200, 120,
  160, 160, 260, 200
};

static const int melodyLength = sizeof(melody) / sizeof(melody[0]);

static bool musicEnabled       = false;
static int  currentNoteIndex   = 0;
static unsigned long noteStart = 0;

void startBackgroundMusic() {
  musicEnabled     = true;
  currentNoteIndex = 0;
  noteStart        = millis();
}

void stopBackgroundMusic() {
  musicEnabled = false;
  noTone(BUZZER_PIN);
}

void updateBackgroundMusic() {
  if (!musicEnabled) return;

  unsigned long now = millis();
  if (now - noteStart < (unsigned long)noteDurations[currentNoteIndex]) {
    return;
  }

  // Move to next note
  currentNoteIndex++;
  if (currentNoteIndex >= melodyLength) {
    currentNoteIndex = 0;
  }

  noteStart = now;

  int freq = melody[currentNoteIndex];
  if (freq == 0) {
    noTone(BUZZER_PIN);
  } else {
    tone(BUZZER_PIN, freq);
  }
}
