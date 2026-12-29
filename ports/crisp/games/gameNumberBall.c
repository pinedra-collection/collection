// NUMBER BALL, Copyright (c) 2021 ABA Games, MIT licence.
// Adapted from crisp-game-lib-games/docs/numberball/main.js at cfb39d2.
#include "cglp.h"
#include <string.h>

typedef struct {
  int value;
  float x, width;
} Floor;
typedef struct {
  int value;
  Vector p, v;
  enum { READY, FLYING, LANDED, FALLING } state;
} Ball;
static Floor floors[32];
static Ball balls[64];
static int floorCount, ballCount, multiplier;
static float scrollV, nextV;
static bool ready;

static void update(void) {
  if (!ticks) {
    floorCount = multiplier = 1;
    floors[0] = (Floor){0, 0, 200};
    ballCount = 0;
    ready = true;
    scrollV = nextV = 0;
  }
  float left = floors[0].x + floors[0].width;
  float scroll = sqrtf(difficulty) * .04f + scrollV + fmaxf(0, left - 100) * .1f;
  scrollV *= .9f;
  nextV = clamp(nextV - .01f, 0, 9);
  int maxValue = (int)clamp(difficulty * 2, 1, 9);
  float right = 0;
  int kept = 0;
  TIMES(floorCount, i) {
    Floor f = floors[i];
    f.x -= scroll;
    color = i ? LIGHT_GREEN : LIGHT_RED;
    rect(f.x, 50, f.width - 2, 10);
    right = f.x + f.width;
    if (f.value) {
      color = RED;
      text(intToChar(f.value), f.x + 7, 55);
      bool match = false;
      TIMES(ballCount, j) {
        Ball b = balls[j];
        if (b.state == LANDED && b.p.x > f.x - 3 && b.p.x < right + 3 && b.value == f.value)
          match = true;
      }
      if (match) {
        play(COIN);
        addScore(f.value * multiplier, f.x + 7, 50);
        if (multiplier < 16)
          multiplier *= 2;
        continue;
      }
    }
    if (i + 1 < floorCount) {
      float x = floors[i + 1].x;
      f.x = right < x + 2 ? f.x + (x - right) * .1f : x - f.width;
    }
    floors[kept++] = f;
  }
  floorCount = kept;
  color = GREEN;
  rect(0, 50, 20, 10);
  color = WHITE;
  rect(20, 50, 13, 10);
  if (floors[0].x + floors[0].width < 30) {
    color = RED;
    text("X", 33, 55);
    play(EXPLOSION);
    gameOver();
    return;
  }
  if (right < 200 && floorCount < 32) {
    play(HIT);
    int value = rndi(0, maxValue) + 1;
    floors[floorCount++] = (Floor){value, 200, rnd(20, 50)};
  }
  if (ticks > 30 && ready && ballCount < 64) {
    int value = 1;
    bool matched = false;
    for (int i = 0; i < 9 && !matched; i++) {
      value = rndi(0, maxValue) + 1;
      TIMES(floorCount, j) if (floors[j].value == value) matched = true;
    }
    play(LASER);
    Ball *b = &balls[ballCount++];
    *b = (Ball){value, {10, 47}, {1, 0}, READY};
    rotate(&b->v, -.1f);
    ready = false;
  }
  for (int i = 0; i < ballCount;) {
    Ball *b = &balls[i];
    Vector *p = &b->p, *v = &b->v;
    if (b->state == READY) {
      if (input.isJustPressed)
        play(SELECT);
      if (input.isPressed) {
        rotate(v, -.01f * difficulty);
        color = BLACK;
        thickness = 2;
        line(p->x + v->x * 3, p->y + v->y * 3, p->x + v->x * 15, p->y + v->y * 15);
      }
      if (input.isJustReleased || vectorAngle(v) < -M_PI * .47f) {
        play(POWER_UP);
        if (multiplier > 1)
          multiplier /= 2;
        scrollV = nextV++;
        vectorMul(v, 5);
        b->state = FLYING;
      }
    } else if (b->state == FLYING) {
      v->y += .1f;
      vectorMul(v, .99f);
      vectorAdd(p, v->x, v->y);
      if (p->y > 47) {
        v->y *= -.5f;
        v->x *= .5f;
        p->y = 47;
        if (fabsf(v->y) < .5f) {
          b->state = LANDED;
          ready = true;
        }
      }
    } else if (b->state == LANDED) {
      v->x *= .9f;
      p->x += v->x;
      v->y = 0;
      if (p->x < 30)
        b->state = FALLING;
    } else {
      v->y += .1f;
      p->y += v->y;
    }
    if (b->state == FLYING || b->state == LANDED) {
      p->x -= scroll;
      TIMES(ballCount, j) {
        Ball *other = &balls[j];
        if (i == j || distanceTo(p, VEC_XY(other->p)) >= 6)
          continue;
        addWithAngle(v, angleTo(&other->p, p->x, p->y), vectorLength(&other->v) * .7f);
        addWithAngle(&other->v, angleTo(p, VEC_XY(other->p)), vectorLength(v) * .7f);
      }
    }
    if (p->y > 63 || p->x > 220 || p->x < -20 || p->y < -50) {
      if (b->state == FLYING)
        ready = true;
      --ballCount;
      memmove(b, b + 1, (ballCount - i) * sizeof *b);
    } else {
      color = BLUE;
      text(intToChar(b->value), p->x, p->y);
      ++i;
    }
  }
  color = BLACK;
  char msg[8];
  snprintf(msg, sizeof msg, "x%d", multiplier);
  text(msg, 3, 10);
}

void addGameNumberBall(void) {
  Options o = {.viewSizeX = 200, .viewSizeY = 60, .soundSeed = 8};
  addGame("NUMBER BALL", "[Hold] Set angle\n[Release] Shoot", NULL, 0, o, update);
}
