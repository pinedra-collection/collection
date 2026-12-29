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
    YAML,                       /* name: value, and as block.name the one below "block:" */
    PERSIST,                    /* persistent extern INDEX name=(INDEX)value; */
};

#include "gen/gamecfg_defs.inc"
#ifdef PND_OVERLAY
#include "overlay/gamecfg_defs.inc"
#endif
#define N(a) ((int)(sizeof a / sizeof a[0]))

typedef struct {
    const char *id;
    const char *file[2];        /* by the data alternative; [0] for the others */
    int fmt;
    const char *prefix;         /* CVAR: a new line's start */
    const char *w, *h, *mode;   /* the keys: the width's, the height's, the mode's (NULL none) */
    const short (*modes)[2];
    int nmodes;
    int aspect;                 /* AspectX and AspectY too (AspectY:AspectX is width:height) */
    const char *group;          /* the modes are numbered anew in each group: the key of the group's number */
    const short *first;         /* each group's first mode, and the end */
    int ngroups;
} gcfg;

/* Abuse has a fixed output size. Leave its separate gameplay framebuffer and
 * player settings in saves/settings.toml to the engine. */
static const gcfg CFGS[] = {
#include "gen/gamecfg.inc"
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
    const char *dot = c->fmt == YAML ? strchr(key, '.') : NULL, *block = key;
    long bl = dot ? dot - key : 0, indent = -1;     /* the block's lines are as far in as its first */
    int in = !dot;
    if (dot)
        key = dot + 1;
    size_t kl = strlen(key);
    for (const char *l = buf; *l;) {
        const char *end = l + strcspn(l, "\r\n"), *p = l, *v = NULL, *ve = NULL;
        while (p < end && (*p == ' ' || *p == '\t'))
            p++;
        if (c->fmt == YAML) {
            if (p < end && *p != '#') {
                if (p == l && dot)
                    in = end - p > bl && !strncmp(p, block, bl) && p[bl] == ':', indent = -1;
                else if (in && indent < 0)
                    indent = p - l;
                if (in && p - l == (dot ? indent : 0) && end - p > (long)kl && !strncmp(p, key, kl) && p[kl] == ':') {
                    for (v = p + kl + 1; v < end && (*v == ' ' || *v == '\t'); v++)
                        ;
                    ve = v + strcspn(v, " \t#\r\n");
                }
            }
        } else if (c->fmt == CVAR) {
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
    /* the height alone: the width is its mode's */
    if (c->h && !c->w) {
        size_t s, e;
        int n = 0;
        if (!find(buf, c, c->h, &s, &e))
            return 0;
        if (sscanf(buf + s, "%5d%n", h, &n) != 1 || s + n != e)
            return -1;
        for (int i = 0; i < c->nmodes; i++)
            if (c->modes[i][1] == *h) {
                *w = c->modes[i][0];
                return 1;
            }
        return -1;
    }
    int m = -1;
    if (c->mode) {
        if (!num(buf, c, c->mode, &m))
            return 0;
        if (c->group && m >= 0) {
            int k = 0;
            num(buf, c, c->group, &k);
            if (k < 0 || k >= c->ngroups || m >= c->first[k + 1] - c->first[k])
                return -1;
            m += c->first[k];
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
        if (c->fmt == YAML) {           /* (its block may be anywhere: only what is there is changed) */
            free(buf);
            return NULL;
        }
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
    if (c->mode || !c->w) {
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
        if (c->group) {
            int k = 0;
            while (mode >= c->first[k + 1])
                k++;
            mode -= c->first[k];
            buf = put(buf, &len, c, c->group, k, 0, nl);
        }
        if (buf && c->mode)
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
