// GROWTH, Copyright (c) 2021 ABA Games. MIT licence.
// https://github.com/abagames/crisp-game-lib-games/blob/cfb39d2f988feb5918eb83697145b5a35adabf58/docs/growth/main.js
#include "cglp.h"

typedef struct {
  float x, vx, size;
} Player;

typedef struct {
  float x, size;
} Enemy;

static Player player;
// Enemies start at x=400 and spawn at least 30 scrolling units apart.
static Enemy enemies[32];
static int enemyCount;
static float nextEnemyDist;

static void update(void) {
  const float floorY = 60;
  if (!ticks) {
    player = (Player){9, 1, 5};
    enemyCount = 0;
    nextEnemyDist = 0;
  }
  float scroll = player.x > 9 ? (player.x - 9) * 0.5f : 0;
  color = LIGHT_BLUE;
  rect(0, floorY, 200, 10);
  if (input.isJustPressed) {
    play(LASER);
  }
  player.size += ((input.isPressed ? 50 : 5) - player.size) *
                 clamp(player.vx, 1, 999) * 0.01f;
  player.vx += (15 / player.size - 1) * 0.02f * sqrtf(difficulty);
  player.x += player.vx - scroll;
  float edge = player.x + player.size * 0.5f;
  if (edge < 1) {
    gameOver();
    return;
  }
  color = YELLOW;
  rect(0, floorY, edge, -player.size);
  nextEnemyDist -= scroll;
  if (nextEnemyDist < 0 && enemyCount < (int)(sizeof enemies / sizeof *enemies)) {
    float size = 3;
    if (rnd(0, 1) >= 0.8f) {
      float factor = rnd(0, 5);
      size += factor * rnd(0, 5);
      if (size < 7) {
        size = 3;
      }
    }
    enemies[enemyCount++] = (Enemy){400, size};
    nextEnemyDist += rnd(30, 50);
  }
  int kept = 0;
  for (int i = 0; i < enemyCount; ++i) {
    Enemy e = enemies[i];
    e.x -= scroll;
    bool larger = e.size > player.size;
    color = larger ? RED : CYAN;
    float scale = e.x > 100 ? (e.x - 100) / 300 + 1 : 1;
    float size = e.size / scale;
    if (rect(e.x / scale, floorY, size, -size).isColliding.rect[YELLOW]) {
      if (larger) {
        play(EXPLOSION);
        gameOver();
        return;
      }
      play(e.size < 5 ? HIT : POWER_UP);
      float speed = sqrtf(e.size);
      particle(e.x, floorY - e.size * 0.5f, speed, speed, 0, M_PI / 2);
      addScore(ceilf(clamp(player.vx, 1, 999) * e.size), e.x, floorY - player.size);
    } else if (e.x + e.size > 0) {
      enemies[kept++] = e;
    }
  }
  enemyCount = kept;
}

void addGameGrowth(void) {
  Options options = {
      .viewSizeX = 200, .viewSizeY = 70, .soundSeed = 30, .isDarkColor = false};
  addGame("GROWTH", "[Hold] Growth", NULL, 0, options, update);
}
