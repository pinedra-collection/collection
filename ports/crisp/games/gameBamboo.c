// BAMBOO, Copyright (c) 2021 ABA Games, MIT licence.
// Adapted from crisp-game-lib-games/docs/bamboo/main.js at cfb39d2.
#include "cglp.h"

static char characters[][CHARACTER_HEIGHT][CHARACTER_WIDTH + 1] = {
    {"  ll  ", "  l  l", "lpppp ", "  prrr", " r    ", "r     "},
    {"   ll ", "   l  ", "lpppp ", " rp  l", "r  r  ", "    r "}};
typedef struct {
  float x, height, speed;
} Stalk;
static Stalk stalks[64];
static int count, direction;
static float next, x, boost, anim;

static void update(void) {
  if (!ticks) {
    count = 0;
    next = boost = anim = 0;
    x = 190;
    direction = 1;
  }
  if (input.isJustPressed) {
    play(SELECT);
    direction = -direction;
  }
  x = wrap(x + direction * difficulty * (1 + boost), -3, 203);
  boost *= .9f;
  anim += difficulty;
  color = BLACK;
  characterOptions.isMirrorX = direction < 0;
  character(input.isPressed || (int)(anim / 20) % 2 ? "b" : "a", x, 87);
  if (--next < 0 && count < 64) {
    stalks[count++] = (Stalk){rnd(5, 195), 0, 1};
    next = rnd(70, 100) / difficulty;
    // The JS countdown resets on every spawn, so all shoots start at speed 1.
    (void)rndi(4, 7);
  }
  int kept = 0;
  TIMES(count, j) {
    Stalk b = stalks[j];
    b.height += b.speed * difficulty * .14f;
    float h = b.height / 4, y = 90 - h / 2;
    if (h < 1) {
      y += (1 - h) * 3;
      h = 1;
    }
    bool hit = false;
    TIMES(4, i) {
      if (b.height < 5)
        color = LIGHT_YELLOW;
      else if (b.height > 50)
        color = GREEN;
      else if (b.height > 25)
        color = i % 2 ? LIGHT_GREEN : GREEN;
      else
        color = b.height > 23 || i % 2 == 0 ? YELLOW : LIGHT_YELLOW;
      Collision c = box(b.x, y, (4 - i) * 2, ceilf(h));
      hit |= c.isColliding.character['a'] || c.isColliding.character['b'];
      y -= h;
    }
    if (hit && !input.isPressed && b.height >= 5) {
      if (b.height <= 25) {
        int points = ceilf((b.height - 5) / 3);
        if (points == 7) {
          points = 10;
          play(POWER_UP);
        } else
          play(COIN);
        addScore(points * points, b.x, 90 - b.height);
        continue;
      }
      play(HIT);
      b.speed *= .6f;
      b.height *= .7f;
      boost = fminf(5, boost + 1);
      direction = -direction;
      particle(b.x, 87, 9, difficulty * (1 + boost) * .5f, direction > 0 ? 0 : M_PI, .4f);
      if (b.height <= 25) {
        play(EXPLOSION);
        continue;
      }
    }
    if (b.height > 50)
      b.speed *= .997f;
    if (b.height >= 89) {
      color = RED;
      text("X", b.x, 3);
      play(RANDOM);
      gameOver();
      return;
    }
    stalks[kept++] = b;
  }
  count = kept;
  color = PURPLE;
  rect(0, 90, 200, 10);
}

void addGameBamboo(void) {
  Options o = {.viewSizeX = 200, .viewSizeY = 100, .soundSeed = 1};
  addGame("BAMBOO", "[Tap] Turn\n[Hold] Through", characters, 2, o, update);
}
