#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "game.h"
#include "renderer.h"

// ----- Internal drawing helpers -----

// 8x8 player sprite
static void drawPlayerSprite(Adafruit_SSD1306 &display, int x, int y) {
  static const uint8_t sprite[8] = {
    0b00111100,
    0b01111110,
    0b01100110,
    0b11111111,
    0b11111111,
    0b11011011,
    0b11011011,
    0b01111110
  };

  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      if (sprite[row] & (1 << (7 - col))) {
        display.drawPixel(x + col, y + row, SSD1306_WHITE);
      }
    }
  }
}

// Simple jump trail under the player when going up
static void drawJumpTrail(Adafruit_SSD1306 &display) {
  if (!isPlayerInAir() || getPlayerVy() >= 0) return;  // only when jumping up

  int px = PLAYER_X + PLAYER_SIZE / 2;
  int py = (int)getPlayerY() + PLAYER_SIZE;

  display.drawPixel(px - 2, py + 1, SSD1306_WHITE);
  display.drawPixel(px,     py + 2, SSD1306_WHITE);
  display.drawPixel(px + 2, py + 1, SSD1306_WHITE);
}

// Draw tower frame and background details
static void drawBackground(Adafruit_SSD1306 &display) {
  // Side walls
  display.drawFastVLine(8, 0, SCREEN_HEIGHT, SSD1306_WHITE);
  display.drawFastVLine(SCREEN_WIDTH - 9, 0, SCREEN_HEIGHT, SSD1306_WHITE);

  // Brick pattern on walls
  for (int y = 6; y < SCREEN_HEIGHT; y += 10) {
    for (int x = 8; x < SCREEN_WIDTH - 8; x += 16) {
      display.drawRect(x, y, 8, 3, SSD1306_WHITE);
    }
  }

  // A few "stars"
  for (int i = 0; i < 4; i++) {
    int sx = (i * 23 + 5) % (SCREEN_WIDTH - 20) + 10;
    int sy = (i * 13 + 7) % 40 + 4;
    display.drawPixel(sx, sy, SSD1306_WHITE);
  }
}

static void drawPlatformSprite(Adafruit_SSD1306 &display,
                               const Platform &p, bool isCurrent) {
  int x = p.x;
  int y = p.y;
  int w = p.w;

  display.fillRect(x, y, w, PLATFORM_HEIGHT, SSD1306_WHITE);
  if (p.type == FAST) {
    for (int i = 0; i < w; i += 4) {
        display.drawFastVLine(x + i, y, PLATFORM_HEIGHT, SSD1306_BLACK);
    }
}

if (p.type == BREAKING) {
  int offset = (millis() / 80) % 2 ? 1 : -1;
  display.drawRect(x + offset, y, w, PLATFORM_HEIGHT, SSD1306_WHITE);
}


  if (isCurrent) {
    display.drawLine(x, y + PLATFORM_HEIGHT,
                     x + w, y + PLATFORM_HEIGHT,
                     SSD1306_WHITE);
  }
}

// Preview platform drawn as outline only (ahead hint)
static void drawPreviewPlatform(Adafruit_SSD1306 &display,
                                const Platform &p) {
  int x = p.x;
  int y = p.y;
  int w = p.w;
  if (p.type == FAST)
    display.drawRect(x, y, w, PLATFORM_HEIGHT, SSD1306_WHITE);

  if (p.type == BREAKING)
    display.drawLine(x, y, x + w, y + PLATFORM_HEIGHT, SSD1306_WHITE);

  else display.drawRect(x, y, w, PLATFORM_HEIGHT, SSD1306_WHITE);
}

static void drawLandingFlash(Adafruit_SSD1306 &display) {
  int frames = getLandingFlashFrames();
  if (frames <= 0) return;

  int px = PLAYER_X;
  int py = (int)getPlayerY();

  display.drawRect(px - 2, py - 2,
                   PLAYER_SIZE + 4, PLAYER_SIZE + 4,
                   SSD1306_WHITE);
  display.drawPixel(px - 3,               py + PLAYER_SIZE / 2, SSD1306_WHITE);
  display.drawPixel(px + PLAYER_SIZE + 3, py + PLAYER_SIZE / 2, SSD1306_WHITE);
}

// ----- Public API -----

void initDisplay(Adafruit_SSD1306 &display) {
  // currently nothing special, but kept for future tuning
  (void)display;
}

void drawIntroScreen(Adafruit_SSD1306 &display) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(10, 6);
  display.println("JUMP");
  display.setCursor(10, 24);
  display.println("TOWER");

  display.setTextSize(1);
  display.setCursor(20, 44);
  display.println("by Waed Iraki");
  display.setCursor(8, 54);
  display.println("Press button to start");
  display.display();
}



// Danger warning near bottom of screen
static void drawDangerWarning(Adafruit_SSD1306 &display) {
  // Player bottom position
  int playerBottom = (int)getPlayerY() + PLAYER_SIZE;

  // Only warn if player is near the bottom 14 pixels
  if (playerBottom < SCREEN_HEIGHT - 14) {
    return;
  }

  // Flashing: on/off every ~120ms
  bool flashOn = ((millis() / 120) % 2) == 0;
  if (!flashOn) return;

  // Draw a thick warning bar at the bottom
  display.fillRect(0, SCREEN_HEIGHT - 8, SCREEN_WIDTH, 8, SSD1306_WHITE);

  // Draw "!!" in black on top of the white bar
  display.setTextSize(1);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(SCREEN_WIDTH / 2 - 6, SCREEN_HEIGHT - 7);
  display.print("!!");

  // Restore text color back to white for other drawing
  display.setTextColor(SSD1306_WHITE);
}


void drawGameFrame(Adafruit_SSD1306 &display) {
  display.clearDisplay();

  drawBackground(display);

  // Platforms: current, next (solid) and preview (outlined)
  drawPlatformSprite(display, getCurrentPlatform(), true);
  drawPlatformSprite(display, getNextPlatform(),    false);
  drawPreviewPlatform(display, getPreviewPlatform());

  // Player + jump trail
  drawPlayerSprite(display, PLAYER_X, (int)getPlayerY());
  drawJumpTrail(display);

  // Landing FX
  drawLandingFlash(display);

  // Danger warning overlay (if near bottom)
  drawDangerWarning(display);

  // Score bar
  display.fillRect(0, 0, SCREEN_WIDTH, 10, SSD1306_BLACK);
  display.drawLine(0, 10, SCREEN_WIDTH, 10, SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(4, 1);
  display.print("LVL: ");
  display.print(getScore());
  display.setCursor(64, 1);
  display.print("BEST: ");
  display.print(getHighScore());

  if (isGameOver()) {
    display.setTextSize(1);
    display.fillRect(16, 18, 96, 30, SSD1306_BLACK);
    display.drawRect(16, 18, 96, 30, SSD1306_WHITE);

    display.setCursor(32, 22);
    display.println("GAME OVER");
    display.setCursor(24, 32);
    display.print("Level ");
    display.print(getScore());
    display.setCursor(22, 40);
    display.println("Press to restart");
  }

  display.display();
}



