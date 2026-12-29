/* gamelist.c - The Games page's list (gamelist.h) */
#define _GNU_SOURCE
#include "gamelist.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

static int by_name(const gl_game *a, const gl_game *b)
{
    int d = strcasecmp(a->name, b->name);
    return d ? d : strcmp(a->id, b->id);
}

static int before(const gl_game *a, const gl_game *b, int order)
{
    if (order == GL_PLAYED && a->played != b->played)
        return a->played > b->played;
    if (order == GL_ADDED && a->ready != b->ready)
        return a->ready > b->ready;
    if (order == GL_ADDED && a->added != b->added)
        return a->added > b->added;
    return by_name(a, b) < 0;
}

void gl_order(const gl_game *g, int *list, int n, int order)
{
    for (int i = 1; i < n; i++) {
        int x = list[i], k = i;
        for (; k > 0 && before(&g[x], &g[list[k - 1]], order); k--)
            list[k] = list[k - 1];
        list[k] = x;
    }
}

static int find(const gl_game *g, int n, const char *id)
{
    for (int i = 0; i < n; i++)
        if (!strcmp(g[i].id, id))
            return i;
    return -1;
}

void gl_played_read(const char *path, gl_game *g, int n)
{
    char line[256], dir[96], script[96];
    long s;
    for (int i = 0; i < n; i++)
        g[i].played = 0;
    FILE *f = fopen(path, "r");
    while (f && fgets(line, sizeof line, f))
        if (sscanf(line, "%95s %95s %ld", dir, script, &s) == 3 && s > 0)
            for (int i = 0; i < n; i++)
                if (!strcmp(g[i].dir, dir) && !strcmp(g[i].script, script))
                    g[i].played = s;
    if (f)
        fclose(f);
}

/* the file written beside its place, then put there: a MiSTer switched off meanwhile keeps the old one */
static FILE *new_file(const char *path, char *tmp, size_t n)
{
    snprintf(tmp, n, "%s.new", path);
    return fopen(tmp, "w");
}

static int put_file(FILE *f, const char *tmp, const char *path)
{
    int ok = fflush(f) == 0 && !ferror(f);
    ok = fclose(f) == 0 && ok;
    if (ok && rename(tmp, path) == 0)
        return 1;
    unlink(tmp);
    return 0;
}

void gl_fav_read(const char *path, gl_game *g, int n)
{
    char line[256], id[96];
    for (int i = 0; i < n; i++)
        g[i].fav = 0;
    FILE *f = fopen(path, "r");
    while (f && fgets(line, sizeof line, f)) {
        int i = sscanf(line, "%95s", id) == 1 ? find(g, n, id) : -1;
        if (i >= 0)
            g[i].fav = 1;
    }
    if (f)
        fclose(f);
}

int gl_fav_write(const char *path, const gl_game *g, int n)
{
    char tmp[1200], line[256], id[96];
    FILE *f = new_file(path, tmp, sizeof tmp), *in;
    if (!f)
        return 0;
    if ((in = fopen(path, "r"))) {
        while (fgets(line, sizeof line, in))
            if (sscanf(line, "%95s", id) == 1 && find(g, n, id) < 0)
                fprintf(f, "%s\n", id);
        fclose(in);
    }
    for (int i = 0; i < n; i++)
        if (g[i].fav)
            fprintf(f, "%s\n", g[i].id);
    return put_file(f, tmp, path);
}

void gl_added(const char *path, gl_game *g, int n)
{
    char tmp[1200], line[256], id[96], (*other)[96] = NULL;
    long v, top = 0, *num = NULL;
    int others = 0, changed = 0, *in = calloc((size_t)n + 1, sizeof *in);
    if (!in)
        return;
    for (int i = 0; i < n; i++)
        g[i].added = 0;
    FILE *f = fopen(path, "r");
    int first = !f;
    while (f && fgets(line, sizeof line, f)) {
        if (sscanf(line, "%ld %95s", &v, id) != 2 || v < 0)
            continue;
        int i = find(g, n, id);
        top = v > top ? v : top;
        if (i >= 0) {
            g[i].added = v, in[i] = 1;
            continue;
        }
        void *a = realloc(other, (size_t)(others + 1) * sizeof *other);    /* a game this version does not know */
        other = a ? a : other;
        void *b = realloc(num, (size_t)(others + 1) * sizeof *num);
        num = b ? b : num;
        if (a && b)
            memcpy(other[others], id, sizeof id), num[others++] = v;
    }
    if (f)
        fclose(f);
    for (int i = 0; i < n; i++)
        if ((g[i].ready || (first && g[i].offline)) && !in[i])
            g[i].added = first ? 0 : top + 1, in[i] = changed = 1;
        else if (!g[i].ready && in[i] && !g[i].offline)
            g[i].added = 0, in[i] = 0, changed = 1;
    if ((changed || first) && (f = new_file(path, tmp, sizeof tmp))) {
        for (int k = 0; k < others; k++)
            fprintf(f, "%ld %s\n", num[k], other[k]);
        for (int i = 0; i < n; i++)
            if (in[i])
                fprintf(f, "%ld %s\n", g[i].added, g[i].id);
        put_file(f, tmp, path);
    }
    free(other);
    free(num);
    free(in);
}
