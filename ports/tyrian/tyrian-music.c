/* tyrian-music.c - Tyrian's music for Pinedra Collection's Music Player, played as OpenTyrian plays it: the
 * songs of the game's music.mus through its Loudness player (lds_play.c), updated 69.5 times a second, on
 * its OPL emulator (opl.c), at twice the emulator's level as the game mixes its music, clipped.
 *
 *   tyrian-music MUSIC.MUS -l                   the songs, a line each: "NUMBER LENGTH FADE NAME", the length
 *                                               and the fade in ms, NUMBER from 1, NAME the game's own
 *   tyrian-music MUSIC.MUS NUMBER MS FADE       the song as 16-bit stereo at 48000 Hz on stdout, MS long, its
 *                                               last FADE ms fading out
 *
 * MUSIC.MUS is the game's file (the freeware's or Tyrian 2000's): a count of songs, where each begins, the
 * songs. A song that loops plays once up to its loop and then fades out over 8 s into the repeat; one that
 * ends plays to its end and 2 s on, for its last notes to fade. The length of each comes from running the
 * player through the song without sound: its writes to the OPL emulator, which only takes them (the player
 * reads nothing back), are dropped then, through the linker's --wrap=adlib_write (the list took 5 s of the
 * MiSTer's processor with them). Built with OpenTyrian's sources (build.sh); GPL 2, as they are. */
#include "lds_play.h"
#include "musmast.h"
#include "opl.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int audioSampleRate = 48000;                    /* opl.h's opl_init(), loudness.h's */

/* the player's writes to the OPL emulator, dropped while a song is measured (-Wl,--wrap=adlib_write) */
static int quiet;
void __real_adlib_write(Bitu idx, Bit8u val);
void __wrap_adlib_write(Bitu idx, Bit8u val);
void __wrap_adlib_write(Bitu idx, Bit8u val)
{
    if (!quiet)
        __real_adlib_write(idx, val);
}

#define RATE 48000
#define UPDATE2 139                             /* twice the player's updates a second, as loudness.c */
#define FADE_MS 8000                            /* a looping song's fade into its repeat */
#define TAIL_MS 2000                            /* after a song's end */
#define MAX_UPDATES (15 * 60 * UPDATE2 / 2)     /* a song that neither loops nor ends: 15 minutes */

static uint8_t *mus;
static long mus_n;
static unsigned songs;
static long pos[1024];

static int load(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return 0;
    fseek(f, 0, SEEK_END);
    mus_n = ftell(f);
    fseek(f, 0, SEEK_SET);
    mus = mus_n > 2 ? malloc((size_t)mus_n) : NULL;
    if (!mus || fread(mus, 1, (size_t)mus_n, f) != (size_t)mus_n) {
        fclose(f);
        return 0;
    }
    fclose(f);
    songs = mus[0] | (unsigned)mus[1] << 8;
    if (songs == 0 || songs >= sizeof pos / sizeof pos[0] || 2 + 4 * (long)songs > mus_n)
        return 0;
    for (unsigned i = 0; i < songs; i++) {
        const uint8_t *p = mus + 2 + 4 * i;
        pos[i] = (long)(p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24);
        if (pos[i] < 2 + 4 * (long)songs || pos[i] > mus_n || (i && pos[i] < pos[i - 1]))
            return 0;
    }
    pos[songs] = mus_n;
    return 1;
}

/* song n (from 0) loaded into the player, the OPL emulator fresh */
static int start(unsigned n)
{
    adlib_init(RATE);
    lds_free();
    return pos[n + 1] > pos[n] && lds_load(mus + pos[n], (size_t)(pos[n + 1] - pos[n]));
}

/* song n's length up to its loop or end in ms, and whether it loops; 0 when it does not load */
static unsigned measure(unsigned n, int *loops)
{
    *loops = 0;
    quiet = 1;
    if (!start(n)) {
        quiet = 0;
        return 0;
    }
    long u = 0;
    while (u < MAX_UPDATES) {
        u++;
        if (!lds_update())
            break;
    }
    quiet = 0;
    *loops = !(u < MAX_UPDATES && !playing);
    return (unsigned)(u * 2000 / UPDATE2);
}

static void list(void)
{
    for (unsigned i = 0; i < songs; i++) {
        int loops;
        unsigned ms = measure(i, &loops);
        if (ms < 500)
            continue;
        char name[64];
        if (i < MUSIC_NUM)
            snprintf(name, sizeof name, "%.47s", musicTitle[i]);
        else
            snprintf(name, sizeof name, "Song %u", i + 1);
        printf("%u %u %u %s\n", i + 1, ms + (loops ? FADE_MS : TAIL_MS), loops ? FADE_MS : 0, name);
    }
}

static int play(unsigned n, unsigned ms, unsigned fade)
{
    if (!start(n))
        return 1;
    const long total = (long)ms * (RATE / 1000), fades = (long)fade * (RATE / 1000);
    const int per = 2 * (RATE / UPDATE2), per_frac = 2 * (RATE % UPDATE2);
    int until = 0, frac = 0;
    static Bit16s mono[4096];
    static int16_t out[2 * 4096];
    long f = 0;
    while (f < total) {
        if (until == 0) {
            lds_update();
            until = per;
            frac += per_frac;
            if (frac >= UPDATE2)
                until++, frac -= UPDATE2;
        }
        int k = until < 4096 ? until : 4096;
        if (k > total - f)
            k = (int)(total - f);
        adlib_getsample(mono, k);
        for (int i = 0; i < k; i++) {
            int32_t s = (int32_t)mono[i] * 2;
            long left = total - (f + i);
            if (fades > 0 && left < fades)
                s = (int32_t)((int64_t)s * left / fades);
            s = s < INT16_MIN ? INT16_MIN : s > INT16_MAX ? INT16_MAX : s;
            out[2 * i] = out[2 * i + 1] = (int16_t)s;
        }
        if (fwrite(out, 4, (size_t)k, stdout) != (size_t)k)
            return 0;               /* the reader has gone */
        f += k;
        until -= k;
    }
    fflush(stdout);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 3 || !load(argv[1])) {
        fprintf(stderr, "usage: tyrian-music MUSIC.MUS -l | NUMBER MS FADE (a readable music.mus)\n");
        return 2;
    }
    if (!strcmp(argv[2], "-l")) {
        list();
        return 0;
    }
    if (argc < 5)
        return 2;
    unsigned n = (unsigned)strtoul(argv[2], NULL, 10);
    if (n < 1 || n > songs)
        return 2;
    return play(n - 1, (unsigned)strtoul(argv[3], NULL, 10), (unsigned)strtoul(argv[4], NULL, 10));
}
