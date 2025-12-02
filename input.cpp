#include <Arduino.h>
#include "config.h"
#include "input.h"

static bool lastButton    = false;
static bool currentButton = false;

void initInput() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  currentButton = (digitalRead(BUTTON_PIN) == LOW);
  lastButton    = currentButton;
}

void updateInput() {
  lastButton    = currentButton;
  currentButton = (digitalRead(BUTTON_PIN) == LOW);
}

bool buttonIsDown() {
  return currentButton;
}

bool buttonJustPressed() {
  return currentButton && !lastButton;
}
