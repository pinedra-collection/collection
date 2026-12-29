#define main game_main
#include "crisp.c"
#undef main
#include "cglp.c"
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>

static void frame(bool down, bool press) {
  setButtonState(0, 0, 0, down, 0, press);
  updateFrame();
  assert(!isShownTooManyHitBoxesMessage);
}

static void capture(int id) {
  char file[32];
  snprintf(file, sizeof file, "frame-%d.bmp", id);
  assert(!SDL_SaveBMP(view, file));
}

static void migration(int n) {
  int before[24] = {0};
  for (int i = 0; i < n; ++i)
    before[i] = 10000 + i;
  FILE *fp = fopen("scores.dat", "wb");
  assert(fp && fwrite(before, sizeof(int), n, fp) == (size_t)n && !fclose(fp));
  loadRecords();
  assert(!memcmp(before, records, sizeof before));
  restartGame(24);
  initInGame();
  score = 50000;
  assert(!mkdir("scores.dat.tmp", 0700));
  gameOver();
  assert(dirty && records[23] == 50000);
  struct stat st;
  assert(!stat("scores.dat", &st) && st.st_size == n * (int)sizeof(int));
  assert(!rmdir("scores.dat.tmp"));
  goToMenu();
  assert(!dirty && !stat("scores.dat", &st) && st.st_size == 96);
  memset(records, 0, sizeof records);
  loadRecords();
  before[23] = 50000;
  assert(!memcmp(before, records, sizeof before));
}

int main(void) {
  openVideo("Crisp Games test", 1);
  initGame();
  assert(isInMenu && gameCount == 25);
  migration(16);
  migration(20);
  migration(24);
  const char *names[] = {"ORBIT MAN", "BAMBOO", "NUMBER BALL", "FLIP O"};
  for (int id = 1; id <= 24; ++id) {
    frame(false, false);
    if (id > 1) {
      frame(true, false);
      frame(false, false);
    }
    if (id == 24)
      capture(0);
    frame(false, true);
    assert(selected == id && hiScore == records[id - 1]);
    if (id >= 21)
      assert(!strcmp(title, names[id - 21]));
    frame(false, false);
    frame(false, true);
    assert(state == STATE_IN_GAME);
    for (int t = 0; t < 400 && state == STATE_IN_GAME; t++) {
      frame(false, t % 45 < 20);
      if (id >= 21 && t == 38)
        capture(id);
    }
    goToMenu();
  }
  frame(false, false);
  frame(true, false);
  frame(false, false);
  frame(false, true);
  assert(selected == 1);
  goToMenu();
  for (int id = 21; id <= 24; id++) {
    restartGame(id);
    float best = 0;
    for (int run = 0; run < 32; ++run) {
      initInGame();
      ticks = 0;
      for (int t = 0; t < 1800 && state == STATE_IN_GAME; ++t) {
        int cycle = 9 + run * 3;
        frame(false, t % cycle < (id == 24 ? 1 : cycle / 2));
      }
      best = fmaxf(score, best);
    }
    printf("%s peak %.0f\n", title, best);
    assert(best > 0);
    goToMenu();
  }
  SDL_FreeSurface(view);
  closeVideo();
  SDL_Quit();
  puts("24 games, menu wrap, 16/20/24 record migration and retry OK");
}
