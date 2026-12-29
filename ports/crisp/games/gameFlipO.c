// FLIP O, Copyright (c) 2021 ABA Games, MIT licence.
// Adapted from crisp-game-lib-games/docs/flipo/main.js at cfb39d2.
#include "cglp.h"

typedef struct {
  Vector p, v;
  float angle;
  int multiplier;
} Ball;
typedef struct {
  Vector p;
  bool bonus;
} Block;
static Ball balls[32];
static Block blocks[160];
static int ballCount, blockCount;
static float nextRow;
static bool flip;

static void spawn(Vector p) {
  if (ballCount < 32)
    balls[ballCount++] = (Ball){p, {1, 0}, rnd(0, M_PI * 2), 1};
}

static bool blockHit(Collision c) {
  return c.isColliding.rect[RED] || c.isColliding.rect[CYAN];
}

static void reflect(Ball *b, float angle, int obstacle) {
  float dot = b->v.x * cosf(angle) + b->v.y * sinf(angle);
  if (dot < 0)
    addWithAngle(&b->v, angle, -1.7f * dot);
  if (obstacle == TRANSPARENT)
    return;
  color = TRANSPARENT;
  TIMES(9, i) {
    addWithAngle(&b->p, angle, 1);
    if (!arc(VEC_XY(b->p), 2, 0, M_PI * 2).isColliding.rect[obstacle])
      break;
  }
}

static float normal(Ball *b, float tilt) {
  return tilt + (b->p.x < 50 ? -M_PI / 2 : M_PI * 1.5);
}

static void update(void) {
  if (!ticks) {
    ballCount = blockCount = 0;
    nextRow = 0;
    flip = false;
    spawn((Vector){80, 10});
  }
  float bottom = 0;
  TIMES(blockCount, i) {
    Block b = blocks[i];
    color = b.bonus ? RED : CYAN;
    box(VEC_XY(b.p), 9, 5);
    bottom = fmaxf(bottom, b.p.y);
  }
  float speed = sqrtf(difficulty);
  float scroll = bottom < 29 ? (30 - bottom) * .1f : speed * .02f;
  if (input.isJustPressed) {
    play(LASER);
    scroll += speed * .3f * ballCount;
    flip = !flip;
  }
  color = LIGHT_CYAN;
  rect(5, 0, 90, 5);
  color = LIGHT_BLUE;
  rect(0, 0, 5, 99);
  rect(95, 0, 5, 99);
  color = BLUE;
  barCenterPosRatio = 0;
  bool lost = blockHit(bar(7, 75, 25, .5f));
  lost |= blockHit(bar(94, 75, 25, M_PI - .5f));
  color = PURPLE;
  float tilt = flip ? -.5f : .5f;
  lost |= blockHit(bar(33, 88, 12, tilt));
  lost |= blockHit(bar(68, 88, 12, M_PI + tilt));
  if (lost) {
    color = RED;
    bar(7, 75, 25, .5f);
    bar(94, 75, 25, M_PI - .5f);
    play(EXPLOSION);
    gameOver();
    return;
  }
  if (input.isJustPressed)
    bar(flip ? 33 : 68, 88, 12, flip ? 0 : M_PI);
  int kept = 0;
  TIMES(ballCount, i) {
    Ball b = balls[i];
    Vector prev = b.p;
    prev.y += scroll;
    b.v.y += .1f;
    vectorMul(&b.v, .99f);
    vectorAdd(&b.p, b.v.x * speed * .5f, b.v.y * speed * .5f + scroll);
    b.angle += b.v.x * .03f + b.v.y * .02f;
    color = BLACK;
    Collision c = arc(VEC_XY(b.p), 2, b.angle, b.angle + M_PI * 2);
    if (blockHit(c)) {
      addScore(b.multiplier++ * ballCount, VEC_XY(b.p));
      color = TRANSPARENT;
      if (!blockHit(arc(prev.x, b.p.y, 2, 0, M_PI * 2)))
        reflect(&b, b.v.x > 0 ? -M_PI : 0, TRANSPARENT);
      if (!blockHit(arc(b.p.x, prev.y, 2, 0, M_PI * 2)))
        reflect(&b, b.v.y > 0 ? -M_PI / 2 : M_PI / 2, TRANSPARENT);
    }
    if (c.isColliding.rect[LIGHT_CYAN]) {
      play(HIT);
      reflect(&b, M_PI / 2, LIGHT_CYAN);
    }
    if (c.isColliding.rect[LIGHT_BLUE]) {
      play(HIT);
      reflect(&b, b.p.x < 50 ? 0 : M_PI, LIGHT_BLUE);
    }
    if (c.isColliding.rect[BLUE])
      reflect(&b, b.p.x < 50 ? .5f - M_PI / 2 : M_PI * 1.5f - .5f, BLUE);
    if (c.isColliding.rect[PURPLE]) {
      Vector before = b.p;
      if (input.isJustPressed) {
        play(JUMP);
        reflect(&b, normal(&b, -tilt), PURPLE);
        reflect(&b, -M_PI / 2, PURPLE);
      }
      reflect(&b, normal(&b, tilt), PURPLE);
      if (input.isJustPressed) {
        vectorAdd(&b.v, b.p.x - before.x, b.p.y - before.y);
        b.multiplier = 1;
      }
    }
    if (b.p.y > 101)
      play(SELECT);
    else
      balls[kept++] = b;
  }
  ballCount = kept;
  if (!ballCount) {
    play(EXPLOSION);
    gameOver();
    return;
  }
  TIMES(ballCount, i) TIMES(ballCount, j) {
    Vector *p = &balls[i].p, *other = &balls[j].p;
    if (i != j && distanceTo(p, other->x, other->y) <= 4)
      reflect(&balls[i], angleTo(other, p->x, p->y), TRANSPARENT);
  }
  color = TRANSPARENT;
  kept = 0;
  TIMES(blockCount, i) {
    Block b = blocks[i];
    b.p.y += scroll;
    if (box(VEC_XY(b.p), 9, 5).isColliding.rect[BLACK]) {
      if (b.bonus) {
        play(POWER_UP);
        spawn(b.p);
      } else
        play(COIN);
    } else if (b.p.y < 104)
      blocks[kept++] = b;
  }
  blockCount = kept;
  nextRow -= scroll;
  while (nextRow < 0) {
    float chance = .1f / ballCount;
    for (int x = 5; x < 40; x += 10) {
      if (rnd(0, 1) < .5f && blockCount + 2 <= 160) {
        blocks[blockCount++] = (Block){{50 - x, -nextRow}, rnd(0, 1) < chance};
        blocks[blockCount++] = (Block){{50 + x, -nextRow}, rnd(0, 1) < chance};
      }
    }
    nextRow += 6;
  }
}

void addGameFlipO(void) {
  Options o = {.viewSizeX = 100, .viewSizeY = 100, .soundSeed = 6, .isDarkColor = true};
  addGame("FLIP O", "[Tap] Flip", NULL, 0, o, update);
}
