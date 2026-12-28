// LLAND, Copyright (c) 2021 ABA Games, MIT licence.
// Port of crisp-game-lib-games/docs/lland/main.js at cfb39d2.
#include "cglp.h"

static char characters[][CHARACTER_HEIGHT][CHARACTER_WIDTH + 1] = {{
    " llll ",
    "l    l",
    " llll ",
    " l  l ",
    "l ll l",
    "ll  ll",
}};

enum { MOUNTAINS = 9, WIDTH = 13 };
typedef struct {
  float y;
  int color;
} Mountain;

static Mountain mountains[MOUNTAINS];
static float shipY, shipV, offset, nextDist, landY;
static int nextMountain, landingIndex;
static bool landed, hasLanded;

static void update(void) {
  if (!ticks) {
    TIMES(MOUNTAINS, i) { mountains[i] = (Mountain){90 - i, RED}; }
    landY = 49;
    mountains[4] = (Mountain){landY, CYAN};
    shipY = 30;
    shipV = offset = nextDist = 0;
    nextMountain = 0;
    landingIndex = 7;
    landed = hasLanded = false;
  }
  TIMES(MOUNTAINS, i) {
    color = mountains[i].color;
    float x = wrap(i * WIDTH + offset - WIDTH, -WIDTH, (MOUNTAINS - 1) * WIDTH);
    rect(x, mountains[i].y, WIDTH, 99);
  }
  color = GREEN;
  Collision ship = character("a", 25, shipY);
  if (landed) {
    if (!input.isJustPressed) return;
    landed = false;
  }
  offset -= difficulty;
  nextDist -= difficulty;
  if (nextDist < 0) {
    Mountain *m = &mountains[nextMountain];
    if (landingIndex > 7 || landingIndex == 1) {
      m->y = rnd(70, 90);
    } else if (landingIndex == 0) {
      m->y = landY = rnd(40, 70);
    } else {
      m->y = rnd(40, 90);
    }
    m->color = landingIndex == 0 ? CYAN : RED;
    if (--landingIndex < 0) landingIndex = 9;
    nextMountain = (nextMountain + 1) % MOUNTAINS;
    nextDist += WIDTH;
  }
  // The initial descent to the first pad is automatic.
  if (hasLanded) {
    if (input.isJustPressed) {
      play(LASER);
      shipV -= 0.4f;
    }
    if (input.isPressed) {
      shipV -= 0.2f;
      particle(24.5f, shipY + 2, 1, 1, M_PI / 2, 1);
    }
  }
  shipV = (shipV + 0.1f) * 0.99f;
  if (shipY < 0 && shipV < 0) shipV = -shipV;
  shipY += shipV * difficulty;

  if (ship.isColliding.rect[CYAN]) {
    play(SELECT);
    particle(24.5f, shipY, 16, 1, 0, M_PI * 2);
    score++;
    shipV = 0;
    shipY = landY - 3;
    TIMES(MOUNTAINS, i) { mountains[i].color = RED; }
    landed = hasLanded = true;
  }
  if (ship.isColliding.rect[RED]) {
    play(EXPLOSION);
    gameOver();
  }
  if (rect(-1, 0, 1, 99).isColliding.rect[CYAN]) {
    color = RED;
    for (float y = landY - 4; y < 99; y += 7) text("X", 2, y);
    play(EXPLOSION);
    gameOver();
  }
}

void addGameLland(void) {
  Options options = {.viewSizeX = 100, .viewSizeY = 100, .soundSeed = 6};
  addGame("LLAND", "[Hold] Thrust up", characters, 1, options, update);
}
