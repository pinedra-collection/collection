/* gamecfg.c - a game's window size in the game's own configuration file (gamecfg.h): the files and
 * their lines as the engines write them. The start scripts look for the same line (the mode's,
 * else the width's) to leave the size to the game. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "gamecfg.h"

enum {
    CVAR,                       /* [set |seta ]name "value" (the Quakes) */
    INI,                        /* name=value */
    PERSIST,                    /* persistent extern INDEX name=(INDEX)value; */
};

/* r_mode's sizes: Yamagi Quake II's (src/client/vid/vid.c), and ioquake3's and its kin's
 * (renderergl1/tr_init.c; one of its kin has the 12th) */
static const short Q2MODES[][2] = {
    { 320, 240 }, { 400, 300 }, { 512, 384 }, { 640, 400 }, { 640, 480 }, { 800, 500 }, { 800, 600 },
    { 960, 720 }, { 1024, 480 }, { 1024, 640 }, { 1024, 768 }, { 1152, 768 }, { 1152, 864 }, { 1280, 800 },
    { 1280, 720 }, { 1280, 960 }, { 1280, 1024 }, { 1366, 768 }, { 1440, 900 }, { 1600, 1200 }, { 1680, 1050 },
    { 1920, 1080 }, { 1920, 1200 }, { 2048, 1536 }, { 2560, 1080 }, { 2560, 1440 }, { 2560, 1600 },
    { 3440, 1440 }, { 3840, 1600 }, { 3840, 2160 }, { 4096, 2160 }, { 5120, 2880 }, { 1600, 900 },
};
static const short Q3MODES[][2] = {
    { 320, 240 }, { 400, 300 }, { 512, 384 }, { 640, 480 }, { 800, 600 }, { 960, 720 }, { 1024, 768 },
    { 1152, 864 }, { 1280, 1024 }, { 1600, 1200 }, { 2048, 1536 }, { 856, 480 }, { 2400, 600 },
};
#ifdef PND_OVERLAY
#include "overlay/gamecfg_defs.inc"
#endif
#define N(a) ((int)(sizeof a / sizeof a[0]))

static const short ROGUE_MODES[][2] = {
    { 640, 480 }, { 960, 720 }, { 1280, 960 }, { 1440, 1080 },
    { 640, 360 }, { 960, 540 }, { 1280, 720 }, { 1920, 1080 },
    { 640, 400 }, { 960, 600 }, { 1280, 800 }, { 1600, 1000 },
};

/* The order of hdmiMode in the Pinedra port of The Force Engine. */
static const short DF_MODES[][2] = {
    { 640, 480 }, { 720, 540 }, { 800, 600 }, { 960, 720 }, { 640, 360 }, { 960, 540 }, { 1280, 720 },
};

typedef struct {
    const char *id;
    const char *file[2];        /* by the data alternative; [0] for the others */
    int fmt;
    const char *prefix;         /* CVAR: a new line's start */
    const char *w, *h, *mode;   /* the keys: the width's, the height's, the mode's (NULL none) */
    const short (*modes)[2];
    int nmodes;
    int aspect;                 /* AspectX and AspectY too (AspectY:AspectX is width:height) */
} gcfg;

#define Q2(id, d) { id, { d "/config.cfg" }, CVAR, "set ", "r_customwidth", "r_customheight", "r_mode", Q2MODES, N(Q2MODES), 0 }
#define Q3(id, f) { id, { f }, CVAR, "seta ", "r_customwidth", "r_customheight", "r_mode", Q3MODES, N(Q3MODES), 0 }
/* Abuse has a fixed output size. Leave its separate gameplay framebuffer and
 * player settings in saves/settings.toml to the engine. */
static const gcfg CFGS[] = {
    { "quake", { "id1/config.cfg" }, CVAR, "", "vid_width", "vid_height", NULL, NULL, 0, 0 },
    { "armagon", { "hipnotic/config.cfg" }, CVAR, "", "vid_width", "vid_height", NULL, NULL, 0, 0 },
    { "dissolution", { "rogue/config.cfg" }, CVAR, "", "vid_width", "vid_height", NULL, NULL, 0, 0 },
    /* the demo's own (q2demo/: run.sh plays it with +set game q2demo when baseq2 has no data) */
    { "q2", { "baseq2/config.cfg", "q2demo/config.cfg" }, CVAR, "set ", "r_customwidth", "r_customheight",
      "r_mode", Q2MODES, N(Q2MODES), 0 },
    Q2("reckoning", "xatrix"),
    Q2("groundzero", "rogue"),
    { "q3", { "home/baseq3/q3config.cfg", "home/demoq3/q3config.cfg" }, CVAR, "seta ", "r_customwidth",
      "r_customheight", "r_mode", Q3MODES, N(Q3MODES), 0 },
    Q3("teamarena", "home/missionpack/q3config.cfg"),
    { "mdk", { "user/settings.cfg" }, INI, "", "exclusive_size", NULL, NULL, NULL, 0, 0 },
    { "darkforces", { "user/settings.ini" }, INI, "", NULL, NULL, "hdmiMode", DF_MODES, N(DF_MODES), 0 },
    { "rogue3d", { "mister-video.cfg" }, INI, "", NULL, NULL, "resolution", ROGUE_MODES, N(ROGUE_MODES), 0 },
#ifdef PND_OVERLAY
#include "overlay/gamecfg_rows.inc"
#endif
};

static const gcfg *lookup(const char *id)
{
    for (int i = 0; i < N(CFGS); i++)
        if (!strcmp(CFGS[i].id, id))
            return &CFGS[i];
    return NULL;
}

const char *gamecfg_file(const char *id, int data)
{
    const gcfg *c = lookup(id);
    if (!c)
        return NULL;
    return data > 0 && data < 2 && c->file[data] ? c->file[data] : c->file[0];
}

static char *load(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    char *buf = NULL;
    size_t n = 0, cap = 0, r;
    do {
        if (cap - n < 4096) {
            char *nb = cap < (1 << 20) ? realloc(buf, cap += 16384) : NULL;
            if (!nb) {
                free(buf), fclose(f);
                return NULL;
            }
            buf = nb;
        }
        r = fread(buf + n, 1, cap - n - 1, f);
        n += r;
    } while (r > 0);
    fclose(f);
    buf[n] = 0;
    *len = n;
    return buf;
}

/* the value of key in buf's lines: its span [*s, *e), 0 not there */
static int find(const char *buf, const gcfg *c, const char *key, size_t *s, size_t *e)
{
    size_t kl = strlen(key);
    for (const char *l = buf; *l;) {
        const char *end = l + strcspn(l, "\r\n"), *p = l, *v = NULL, *ve = NULL;
        while (p < end && (*p == ' ' || *p == '\t'))
            p++;
        if (c->fmt == CVAR) {
            if (!strncmp(p, "set", 3) && (p[3] == ' ' || (p[3] && strchr("asu", p[3]) && p[4] == ' ')))
                for (p += 3; p < end && *p != ' '; p++)
                    ;
            while (p < end && *p == ' ')
                p++;
            if (end - p > (long)kl && !strncmp(p, key, kl) && (p[kl] == ' ' || p[kl] == '\t')) {
                for (v = p + kl; v < end && (*v == ' ' || *v == '\t'); v++)
                    ;
                if (v < end && *v == '"') {
                    v++;
                    ve = memchr(v, '"', end - v);
                    if (!ve)
                        ve = end;
                } else {
                    for (ve = v; ve < end && *ve != ' ' && *ve != '\t'; ve++)
                        ;
                }
            }
        } else if (c->fmt == INI) {
            if (end - p > (long)kl && !strncmp(p, key, kl) && p[kl] == '=')
                v = p + kl + 1, ve = end;
        } else {
            const char *k = memmem(p, end - p, key, kl);
            if (k && k + kl < end && k[kl] == '=') {
                v = k + kl + 1;
                if (!strncmp(v, "(INDEX)", 7))
                    v += 7;
                for (ve = v; ve < end && (*ve == '-' || (*ve >= '0' && *ve <= '9')); ve++)
                    ;
            }
        }
        if (v) {
            *s = v - buf, *e = ve - buf;
            return 1;
        }
        l = end + strspn(end, "\r\n");
    }
    return 0;
}

static int num(const char *buf, const gcfg *c, const char *key, int *v)
{
    size_t s, e;
    if (!find(buf, c, key, &s, &e))
        return 0;
    *v = atoi(buf + s);
    return 1;
}

static void path_of(char *p, size_t n, const char *dir, const char *id, int data)
{
    snprintf(p, n, "%s/%s", dir, gamecfg_file(id, data));
}

/* what gamecfg_read says of buf */
static int size_in(const char *buf, const gcfg *c, int *w, int *h)
{
    /* MDK SDL stores both dimensions in a single key. */
    if (c->w && !c->h) {
        size_t s, e;
        int n = 0;
        if (!find(buf, c, c->w, &s, &e))
            return 0;
        return sscanf(buf + s, "%5dx%5d%n", w, h, &n) == 2 && s + n == e && *w > 0 && *h > 0 ? 1 : -1;
    }
    int m = -1;
    if (c->mode) {
        if (!num(buf, c, c->mode, &m))
            return 0;
        if (c->modes == ROGUE_MODES) {
            int aspect = 0;
            num(buf, c, "aspect", &aspect);
            if (m < 0 || m >= 4 || aspect < 0 || aspect >= 3)
                return -1;
            m += 4 * aspect;
        }
        if (m >= 0) {
            if (m >= c->nmodes)
                return -1;
            *w = c->modes[m][0], *h = c->modes[m][1];
            return 1;
        }
        if (m != -1 || !c->w)
            return -1;
    } else if (!num(buf, c, c->w, w)) {
        return 0;
    }
    if (!num(buf, c, c->w, w) || !num(buf, c, c->h, h) || *w <= 0 || *h <= 0)
        return -1;
    return 1;
}

int gamecfg_read(const char *dir, const char *id, int data, int *w, int *h)
{
    const gcfg *c = lookup(id);
    char p[1024];
    size_t len;
    if (!c)
        return 0;
    path_of(p, sizeof p, dir, id, data);
    char *buf = load(p, &len);
    if (!buf)
        return 0;
    int r = size_in(buf, c, w, h);
    free(buf);
    return r;
}

/* key's value v into buf: replaced, or a line of its own at the end */
static char *put(char *buf, size_t *len, const gcfg *c, const char *key, int v, int height, const char *nl)
{
    char value[32], line[160];
    const char *ins = value;
    size_t s, e;
    if (height)
        snprintf(value, sizeof value, "%dx%d", v, height);
    else
        snprintf(value, sizeof value, "%d", v);
    if (!find(buf, c, key, &s, &e)) {
        const char *sep = *len && buf[*len - 1] != '\n' ? nl : "";
        if (c->fmt == CVAR)
            snprintf(line, sizeof line, "%s%s%s \"%s\"%s", sep, c->prefix, key, value, nl);
        else if (c->fmt == INI)
            snprintf(line, sizeof line, "%s%s=%s%s", sep, key, value, nl);
        else
            snprintf(line, sizeof line, "%spersistent extern INDEX %s=(INDEX)%s;%s", sep, key, value, nl);
        ins = line;
        s = e = *len;
    }
    size_t n = strlen(ins);
    char *nb = realloc(buf, *len + n + 1);
    if (!nb) {
        free(buf);
        return NULL;
    }
    memmove(nb + s + n, nb + e, *len - e + 1);
    memcpy(nb + s, ins, n);
    *len = *len - (e - s) + n;
    return nb;
}

int gamecfg_write(const char *dir, const char *id, int data, int w, int h)
{
    const gcfg *c = lookup(id);
    char p[1024], tmp[1100];
    size_t len;
    int ow, oh;
    if (!c)
        return 0;
    path_of(p, sizeof p, dir, id, data);
    char *buf = load(p, &len);
    if (!buf)
        return 0;
    if (!size_in(buf, c, &ow, &oh)) {
        free(buf);
        return 0;
    }
    const char *nl = strstr(buf, "\r\n") ? "\r\n" : "\n";
    if (c->mode) {
        int mode = -1;
        if (!c->w) {
            for (int i = 0; i < c->nmodes; i++)
                if (c->modes[i][0] == w && c->modes[i][1] == h)
                    mode = i;
            if (mode < 0) {
                free(buf);
                return -1;
            }
        }
        if (c->modes == ROGUE_MODES) {
            buf = put(buf, &len, c, "aspect", mode / 4, 0, nl);
            mode %= 4;
        }
        if (buf)
            buf = put(buf, &len, c, c->mode, mode, 0, nl);
    }
    if (buf && c->w)
        buf = put(buf, &len, c, c->w, w, c->h ? 0 : h, nl);
    if (buf && c->h)
        buf = put(buf, &len, c, c->h, h, 0, nl);
    if (buf && c->aspect) {
        int a = w, b = h, t;
        while (b)
            t = a % b, a = b, b = t;
        buf = put(buf, &len, c, "AspectX", h / a, 0, nl);
        if (buf)
            buf = put(buf, &len, c, "AspectY", w / a, 0, nl);
    }
    if (!buf)
        return -1;
    /* written whole, then put in place (exFAT: the old file removed first) */
    snprintf(tmp, sizeof tmp, "%s.new", p);
    FILE *f = fopen(tmp, "wb");
    int ok = f && fwrite(buf, 1, len, f) == len;
    if (f)
        ok = fclose(f) == 0 && ok;
    free(buf);
    if (!ok) {
        unlink(tmp);
        return -1;
    }
    unlink(p);
    return rename(tmp, p) == 0 ? 1 : -1;
}
