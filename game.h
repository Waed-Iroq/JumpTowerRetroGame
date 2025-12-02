#pragma once
#include "config.h"

enum PlatformType {
  NORMAL,
  FAST,
  BREAKING
};

struct Platform {
  int x;
  int y;
  int w;
  int vx;
  PlatformType type;           // what kind of platform it is      
};

void initGame();
void updateGame(bool jumpPressed);

// Read-only accessors for renderer
const Platform& getCurrentPlatform();
const Platform& getNextPlatform();
const Platform& getPreviewPlatform();

float getPlayerY();
bool  isPlayerInAir();
float getPlayerVy();

int   getScore();
int   getHighScore();
bool  isGameOver();
bool  hasWon();

// Landing flash for renderer
int   getLandingFlashFrames();
