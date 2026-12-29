// ORBIT MAN, Copyright (c) 2021 ABA Games, MIT licence.
// Adapted from crisp-game-lib-games/docs/orbitman/main.js at cfb39d2.
#include "cglp.h"

typedef struct {
  Vector p;
  float radius;
  bool destroyed, pierced;
} Planet;

static Planet planets[64];
static int count, home, direction, multiplier;
static Vector man;
static float nextDistance, flying, angle;
static struct {
  float x, y, speed;
} stars[20];

static void update(void) {
  if (!ticks) {
    planets[0] = (Planet){.p = {50, 0}, .radius = 5};
    count = direction = multiplier = 1;
    home = 0;
    man = planets[0].p;
    angle = M_PI / 2;
    nextDistance = 20;
    flying = 0;
    TIMES(20, i) {
      stars[i].x = rnd(0, 99);
      stars[i].y = rnd(0, 99);
      stars[i].speed = rnd(3, 6);
    }
  }
  flying = clamp(flying - difficulty, 1, 99);
  Planet origin = planets[home];
  float scroll = sqrtf(difficulty) * .05f + fmaxf(0, 80 - origin.p.y) * .1f / flying;
  color = LIGHT_BLACK;
  hasCollision = false;
  TIMES(20, i) {
    stars[i].y += scroll / stars[i].speed;
    if (stars[i].y > 99) {
      stars[i].x = rnd(0, 99);
      stars[i].y = 0;
      stars[i].speed = rnd(3, 6);
    }
    rect(stars[i].x, stars[i].y, 1, 1);
  }
  hasCollision = true;
  nextDistance -= scroll;
  while (nextDistance < 0 && count < 64) {
    float r = rnd(4, 9);
    planets[count++] = (Planet){.p = {rnd(10 + r, 90 - r), nextDistance - 30}, .radius = r};
    nextDistance += r * rnd(1, 2);
  }
  angle += difficulty * .03f * direction;
  color = LIGHT_BLUE;
  thickness = 4;
  barCenterPosRatio = -origin.radius * .015f;
  bar(VEC_XY(origin.p), 99, angle);
  barCenterPosRatio = .5f;
  thickness = 3;
  color = BLACK;
  float farthest = 0;
  int target = -1, kept = 0, hits = 0, oldHome = home;
  origin.p.y += scroll;
  TIMES(count, i) {
    Planet p = planets[i];
    if (p.destroyed) {
      particle(VEC_XY(p.p), ceilf(p.radius * 4), sqrtf(p.radius) * .5f, 0, M_PI * 2);
      continue;
    }
    p.p.y += scroll;
    Collision c = arc(VEC_XY(p.p), p.radius, 0, M_PI * 2);
    p.pierced = i == oldHome;
    if (i == oldHome)
      home = kept;
    else {
      if (c.isColliding.rect[BLACK] || p.p.y > 100 + p.radius * 2)
        continue;
      if (p.p.y > -p.radius - 4 && c.isColliding.rect[LIGHT_BLUE]) {
        p.pierced = true;
        hits++;
        float d = distanceTo(&origin.p, VEC_XY(p.p));
        if (d > farthest) {
          target = kept;
          farthest = d;
        }
      }
    }
    planets[kept++] = p;
  }
  count = kept;
  if (input.isJustPressed) {
    if (target < 0) {
      play(EXPLOSION);
      gameOver();
      return;
    }
    play(POWER_UP);
    if (multiplier > 1)
      multiplier--;
    if (hits > 1)
      play(HIT);
    TIMES(count, i) {
      if (i != target && planets[i].pierced) {
        planets[i].destroyed = true;
        addScore(multiplier++, VEC_XY(planets[i].p));
      }
    }
    home = target;
    angle += M_PI;
    direction = -direction;
    flying = 20;
  }
  Planet *p = &planets[home];
  Vector goal = p->p;
  addWithAngle(&goal, angle, p->radius);
  vectorAdd(&man, (goal.x - man.x) * .1f, (goal.y - man.y) * .1f);
  color = CYAN;
  thickness = 2;
  Vector tip = man;
  addWithAngle(&tip, angle, 4);
  for (int sign = -1; sign <= 1; sign += 2) {
    Vector wing = tip;
    addWithAngle(&wing, angle + sign * M_PI * .75f, 3);
    line(VEC_XY(tip), VEC_XY(wing));
  }
  Vector head = tip, left = tip, right = tip;
  addWithAngle(&head, angle, 4);
  addWithAngle(&left, angle - M_PI * .3f, 3);
  addWithAngle(&right, angle + M_PI * .3f, 3);
  line(VEC_XY(tip), VEC_XY(head));
  line(VEC_XY(left), VEC_XY(right));
  if (p->p.y - p->radius > 99) {
    play(EXPLOSION);
    gameOver();
  }
}

void addGameOrbitMan(void) {
  Options o = {.viewSizeX = 100, .viewSizeY = 100, .soundSeed = 600, .isDarkColor = true};
  addGame("ORBIT MAN", "[Tap] Launch", NULL, 0, o, update);
}
