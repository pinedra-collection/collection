// CYWALL, Copyright (c) 2021 ABA Games. MIT licence.
// C adaptation of crisp-game-lib-games/docs/cywall/main.js for Pinedra.
#include "cglp.h"

typedef struct {
  Vector pos;
  float radius, angle, speed, length;
  int bars;
} Circle;

// At least 20 pixels between spawns, at most 159 pixels of travel.
// Keep spawn order so the player's destination is always the next entry.
static Circle circles[12];
static int count, player;
static float addDist;

static void addCircle(void) {
  Circle *c = &circles[count++];
  c->radius = rnd(20, 30);
  vectorSet(&c->pos, rnd(20, 80), -c->radius);
  c->bars = rndi(1, 4);
  c->angle = rnd(0, 2 * M_PI);
  c->speed = rnd(0.02f, 0.05f);
  c->speed *= RNDPM() * difficulty;
  c->length = rnd(10, 20);
  addDist += rnd(20, 40);
}

static void update(void) {
  if (ticks == 0) {
    count = player = 0;
    addDist = 0;
  }
  if (addDist <= 0) addCircle();
  float y = circles[player].pos.y;
  float scroll = difficulty * 0.1f;
  if (y < 50) scroll += (50 - y) * 0.05f;
  addDist -= scroll;
  score += scroll;
  if (y > 99) {
    play(EXPLOSION);
    gameOver();
    return;
  }

  thickness = 3;
  int kept = 0, current = player;
  for (int i = 0; i < count; ++i) {
    Circle *c = &circles[i];
    c->pos.y += scroll;
    if (i < current && c->pos.y > 99 + c->radius) continue;
    if (i == current) player = kept;
    color = (i == current || i == current + 1) ? CYAN : RED;
    box(VEC_XY(c->pos), 3, 3);
    color = RED;
    c->angle += c->speed;
    for (int j = 0; j < c->bars; ++j) {
      float a = c->angle + j * 2 * M_PI / c->bars;
      Vector p = c->pos;
      addWithAngle(&p, a, c->radius);
      bar(VEC_XY(p), c->length, a + M_PI / 2);
    }
    circles[kept++] = *c;
  }
  count = kept;

  color = CYAN;
  Vector p = circles[player].pos;
  if (player + 1 >= count || !input.isJustPressed) {
    box(VEC_XY(p), 5, 5);
    return;
  }
  Vector target = circles[++player].pos;
  if (line(VEC_XY(p), VEC_XY(target)).isColliding.rect[RED]) {
    play(EXPLOSION);
    gameOver();
    return;
  }
  play(COIN);
  Vector step = {(target.x - p.x) / 9, (target.y - p.y) / 9};
  float angle = vectorAngle(&step) + M_PI;
  for (int i = 0; i < 9; ++i) {
    particle(VEC_XY(p), 4, 2, angle, 0.5f);
    vectorAdd(&p, VEC_XY(step));
  }
}

void addGameCywall(void) {
  Options options = {.viewSizeX = 100, .viewSizeY = 100, .soundSeed = 27};
  addGame("CYWALL", "[Tap] Move", NULL, 0, options, update);
}
