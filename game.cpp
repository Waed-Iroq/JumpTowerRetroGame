#include <Arduino.h>
#include <Preferences.h>   // for saving high score in flash
#include "game.h"
#include "sound.h"

// ----- Game state -----

static Platform currentPlat;
static Platform nextPlat;
static Platform previewPlat;   // second platform ahead (preview)

static float playerY;
static float playerVy;
static bool  inAir    = false;
static bool  gameOver = false;
static bool  won      = false; 

static bool standingOnBreaking = false;
static unsigned long breakingDeadline = 0; // millis at landing time

// kept for future use if you want

static int   score      = 0;
static int   highScore  = 0;

// Visual FX
static int landFlashFrames = 0;

// High score storage
static Preferences prefs;
static bool prefsInitialized = false;

// ----- Difficulty helpers -----

static int difficultyLevel() {
  return score; // level 0,1,2,...
}

static int currentSpacing() {
  int d = difficultyLevel();
  int s = BASE_LEVEL_SPACING - d; // shrink spacing as we climb
  if (s < MIN_SPACING) s = MIN_SPACING;
  return s;
}

static void computePlatformWidthRange(int &minW, int &maxW) {
  int d = difficultyLevel();
  // platforms become narrower as difficulty increases
  minW = BASE_MIN_PLAT_W - d * 2;
  maxW = BASE_MAX_PLAT_W - d * 2;

  if (minW < MIN_PLAT_W_LIMIT) minW = MIN_PLAT_W_LIMIT;
  if (maxW < minW) maxW = minW;
}

static int currentPlatformSpeed() {
  int d = difficultyLevel();
  int speed = 1 + d / 3;  // increase speed every ~3 levels
  if (speed > MAX_PLATFORM_SPEED) speed = MAX_PLATFORM_SPEED;
  return speed;
}

// ----- Platform factory -----

static Platform makeRandomPlatform(int y) {
  Platform p;

  int minW, maxW;
  computePlatformWidthRange(minW, maxW);
  p.w = random(minW, maxW + 1);

  // keep inside tower frame margins
  p.x = random(10, SCREEN_WIDTH - 10 - p.w + 1);
  p.y = y;

  int speed = currentPlatformSpeed();
  p.vx = (random(0, 2) == 0) ? speed : -speed;



  // ----- choose platform type -----
  int r = random(0, 100);
  if (r < 40) {
    p.type = NORMAL;

  } else if (r < 60) {
    p.type = FAST;
    p.vx *= 2;           // faster

  } else {
    p.type = BREAKING;
    // breakStartTime/breakingActive will be set when player lands on it
  }

  return p;
}



// ----- Reset -----

static void resetGame() {
  score           = 0;
  gameOver        = false;
  won             = false;
  inAir           = false;
  playerVy        = 0;
  landFlashFrames = 0;

  // bottom platform – centered under player
  currentPlat.w = BASE_MAX_PLAT_W;
  currentPlat.x = PLAYER_X - (currentPlat.w - PLAYER_SIZE) / 2;
  currentPlat.x = clampInt(currentPlat.x, 10, SCREEN_WIDTH - 10 - currentPlat.w);
  currentPlat.y = BASE_Y;
  currentPlat.vx = 0; // bottom one is static

  // first moving platform above
  nextPlat = makeRandomPlatform(BASE_Y - BASE_LEVEL_SPACING);
  currentPlat.type = NORMAL;
  standingOnBreaking = false;
  // second platform (preview) above the next one
  {
    int y2 = nextPlat.y - currentSpacing();
    if (y2 < 10) y2 = 10;
    previewPlat = makeRandomPlatform(y2);
  }

  playerY = currentPlat.y - PLAYER_SIZE;

  // start background music for new run
  startBackgroundMusic();
}

// ----- Public init -----

void initGame() {
  if (!prefsInitialized) {
    prefs.begin("jumptower", false);
    highScore = prefs.getInt("highscore", 0);
    prefsInitialized = true;
  }

  resetGame();
}

// ----- Internal update helpers -----

static void updatePlatforms() {
  auto moveAndBounce = [](Platform &p) {
    p.x += p.vx;
    if (p.x <= 10 || p.x + p.w >= SCREEN_WIDTH - 10) {
      p.vx = -p.vx;
      p.x += p.vx;
    }
  };

  moveAndBounce(nextPlat);
  moveAndBounce(previewPlat);
}




static void updatePlayer(bool buttonPressed) {
  if (!gameOver) {

    // 1. If we are standing on a breaking platform, check timeout
    if (!inAir && standingOnBreaking) {
      unsigned long now = millis();
      if ((long)(now - breakingDeadline) >= 0) {
        // 3 seconds passed since landing on breaking platform → die
        gameOver = true;
        won      = false;
        stopBackgroundMusic();
        playBeep(300, 250);
        standingOnBreaking = false;
        return; // stop updating this frame
      }
    }

    // 2. Start jump only if on a platform
    if (buttonPressed && !inAir) {

      // If you press jump BEFORE timeout, it's allowed (we already checked timeout above)
      inAir    = true;
      playerVy = JUMP_VELOCITY;
      standingOnBreaking = false;  // no longer standing on it once you jump
      playBeep(1600, 60);
    }

    // 3. Physics integration while in the air
    if (inAir) {
      playerVy += GRAVITY;
      float prevY = playerY;
      playerY += playerVy;

      // Check landing on *next* platform: crossing its top edge
      int playerBottomPrev = (int)(prevY + PLAYER_SIZE);
      int playerBottomNow  = (int)(playerY + PLAYER_SIZE);
      int platTop          = nextPlat.y;

      bool crossedPlatTop = (playerBottomPrev <= platTop) &&
                            (playerBottomNow  >= platTop);

      int playerLeft  = PLAYER_X;
      int playerRight = PLAYER_X + PLAYER_SIZE;
      int platLeft    = nextPlat.x;
      int platRight   = nextPlat.x + nextPlat.w;

      bool overlapX = (playerRight > platLeft) && (playerLeft < platRight);

      if (crossedPlatTop && overlapX && playerVy > 0) {
        bool landedOnBreaking = (nextPlat.type == BREAKING);

        // Land successfully
        inAir    = false;
        playerVy = 0;
        playerY  = nextPlat.y - PLAYER_SIZE;
        
        // Promote platforms:
        // next becomes current, preview becomes next, new preview above
        currentPlat = nextPlat;
        nextPlat    = previewPlat;

        //  🔥 Breaking logic: start/clear the 3-second decision window
        if (landedOnBreaking) {
          standingOnBreaking = true;
          breakingDeadline   = millis() + 3000UL;  // 3 seconds from landing
        } else {
          standingOnBreaking = false;
        }

        int newY = nextPlat.y - currentSpacing();
        if (newY < 10) newY = 10;
        previewPlat = makeRandomPlatform(newY);

        // Move everything down a bit to simulate climbing
        int offset = BASE_Y - currentPlat.y;
        currentPlat.y += offset;
        nextPlat.y    += offset;
        previewPlat.y += offset;
        playerY       += offset;

        score++;
        landFlashFrames = 6;  // short flash effect

        // Update high score
        if (score > highScore) {
          highScore = score;
          prefs.putInt("highscore", highScore);
        }

        // landing sound pitch increases with level
        int landingFreq = 800 + score * 70;
        if (landingFreq > 2300) landingFreq = 2300;
        playBeep(landingFreq, 60);

        // No fixed max level anymore: levels are unlimited
      }

      // Fall off screen → game over (lose)
      if (playerY > SCREEN_HEIGHT) {
        gameOver = true;
        won      = false;
        stopBackgroundMusic();
        playBeep(300, 250);
      }
    }
  } else {
    // On game over screen, button restarts
    if (buttonPressed) {
      resetGame();
      playBeep(1200, 120);
    }
  }
}






// ----- Public update -----

void updateGame(bool jumpPressed) {
  updatePlatforms();
  updatePlayer(jumpPressed);

  // landing flash countdown
  if (landFlashFrames > 0) {
    landFlashFrames--;
  }
}

// ----- Accessors for renderer -----

const Platform& getCurrentPlatform()  { return currentPlat;    }
const Platform& getNextPlatform()     { return nextPlat;       }
const Platform& getPreviewPlatform()  { return previewPlat;    }

float getPlayerY()    { return playerY;   }
bool  isPlayerInAir() { return inAir;     }
float getPlayerVy()   { return playerVy;  }

int   getScore()      { return score;     }
int   getHighScore()  { return highScore; }
bool  isGameOver()    { return gameOver;  }
bool  hasWon()        { return won;       }

int   getLandingFlashFrames() { return landFlashFrames; }
