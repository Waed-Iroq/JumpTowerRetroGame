#pragma once
#include <Arduino.h>

// Screen / display
constexpr int SCREEN_WIDTH  = 128;
constexpr int SCREEN_HEIGHT = 64;
constexpr int OLED_RESET    = -1;

// Hardware pins
constexpr int BUTTON_PIN = 4;   // push button (one side to GND)
constexpr int BUZZER_PIN = 23;  // buzzer

// Player
constexpr int PLAYER_SIZE = 8;
constexpr int PLAYER_X    = SCREEN_WIDTH / 2 - PLAYER_SIZE / 2;

// Physics
constexpr float GRAVITY        = 0.7f;
constexpr float JUMP_VELOCITY  = -8.8f;

// Tower layout
constexpr int PLATFORM_HEIGHT    = 3;
constexpr int BASE_Y             = 52;  // first (bottom) platform
constexpr int BASE_LEVEL_SPACING = 18;  // base vertical distance between platforms
constexpr int BASE_MIN_PLAT_W    = 30;
constexpr int BASE_MAX_PLAT_W    = 60;
constexpr int MIN_SPACING        = 10;  // minimum allowed spacing
constexpr int MIN_PLAT_W_LIMIT   = 16;  // minimum allowed platform width
constexpr int MAX_PLATFORM_SPEED = 5;   // cap on horizontal speed

// Game progression
constexpr int MAX_LEVEL = 10;   // reach this → win

// Timing
constexpr int FRAME_TIME = 30;  // ~33 FPS

// Small helper
inline int clampInt(int v, int lo, int hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}
