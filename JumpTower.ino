#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "config.h"
#include "input.h"
#include "sound.h"
#include "game.h"
#include "renderer.h"

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

unsigned long lastFrame = 0;

void setup() {
  Wire.begin(21, 22); // SDA, SCL for ESP32

  initInput();
  initSound();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for (;;); // stop if display failed
  }

  randomSeed(analogRead(0));  // some randomness

  initDisplay(display);
  initGame();

  // Intro screen
  drawIntroScreen(display);

  // Wait for first press
  while (true) {
    updateInput();
    if (buttonJustPressed()) {
      playBeep(1200, 120);
      break;
    }
    delay(10);
  }
}

void loop() {
  unsigned long now = millis();
  if (now - lastFrame < FRAME_TIME) {
    //updateBackgroundMusic();   // keep music flowing even when frame skipped
    return;
  }
  lastFrame = now;

  updateInput();
  bool jumpPressed = buttonJustPressed();

  updateGame(jumpPressed);
  drawGameFrame(display);
  //updateBackgroundMusic();
}

