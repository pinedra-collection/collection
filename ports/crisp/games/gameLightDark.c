// LIGHT DARK, copyright (c) 2021 ABA Games. See LICENSE-games.txt.
// C adaptation of docs/lightdark/main.js at cfb39d2f.
#include "cglp.h"

static char sprites[][6][7] = {
    {"    ll", "   l  ", "  l   ", "  ll  ", " l  l ", "l    l"},
    {"  ll  ", "  l   ", "  l   ", "  ll  ", "  ll  ", " l  l "},
    {"  ll  ", "  ll  ", " llll ", " llll ", "llllll", "llllll"}
};

typedef struct { float x; bool spike, dark; } Item;
// Each lane spans x=-3..278, with at least six pixels between objects.
static Item items[100];
static int count, multiplier, popup;
static float height, speed, distanceLeft[2];
static bool jumping, dark, nextSpike[2];

static void update(void) {
    if (!ticks) {
        count = 0;
        for (int i = 0; i < 10; ++i)
            items[count++] = (Item){(i < 5 ? 25 : 99) + i * 9, false, i >= 5};
        distanceLeft[0] = 200;
        distanceLeft[1] = 300;
        nextSpike[0] = false;
        nextSpike[1] = true;
        dark = jumping = false;
        speed = height = 0;
        multiplier = 1;
        popup = 0;
    }
    const float scroll = 2 * difficulty;
    color = LIGHT_BLACK;
    rect(0, 50, 200, 50);
    if (!jumping) {
        if (input.isJustPressed) {
            dark = !dark;
            play(dark ? LASER : JUMP);
            speed = 3 * sqrtf(difficulty);
            height = 7;
            jumping = true;
            popup = 0;
        }
    } else {
        if (input.isJustPressed) {
            play(HIT);
            dark = !dark;
        }
        speed -= (input.isPressed ? 0.1f : 0.5f) * difficulty;
        height += speed;
        if (height < 0) {
            height = 0;
            jumping = false;
        }
    }
    color = dark ? WHITE : BLACK;
    characterOptions.isMirrorY = dark;
    character(jumping || (int)(ticks * difficulty / 10) % 2 ? "b" : "a",
              9, dark ? 53 + height : 47 - height);

    int kept = 0;
    for (int i = 0; i < count; ++i) {
        Item o = items[i];
        float y = o.dark ? 54 : 46;
        color = o.dark ? WHITE : BLACK;
        characterOptions.isMirrorY = o.dark;
        Collision hit = o.spike ? character("c", o.x, y) : text("o", o.x, y);
        if (hit.isColliding.character['a'] || hit.isColliding.character['b']) {
            if (o.spike) {
                play(EXPLOSION);
                gameOver();
            } else {
                play(o.dark ? SELECT : COIN);
                addScore(multiplier++, o.x + popup++ * 7, y);
                continue;
            }
        }
        o.x -= scroll;
        if (o.x >= -3) items[kept++] = o;
        else if (!o.spike && multiplier > 1) --multiplier;
    }
    characterOptions.isMirrorY = false;
    count = kept;
    for (int lane = 0; lane < 2; ++lane) {
        distanceLeft[lane] -= scroll;
        bool spike = nextSpike[lane];
        int step = spike ? 6 : 9;
        int length = spike ? rndi(5, 15) : rndi(4, 8);
        if (distanceLeft[lane] < 0) {
            for (int j = 0; j < length && count < 100; ++j)
                items[count++] = (Item){200 + j * step, spike, lane != 0};
            distanceLeft[lane] = length * step + rnd(40, 120);
            nextSpike[lane] = !spike;
        }
    }
}

void addGameLightDark(void) {
    addGame("LIGHT DARK", "[Tap] Jump\n[Hold] Fly", sprites, 3,
            (Options){200, 100, 6, false}, update);
}
