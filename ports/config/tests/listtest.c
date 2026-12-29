/* listtest.c - The Games page's list (gamelist.c): its orders, and the files of the playing time, the favorites and the
 * games added. On a PC: cc -o listtest tests/listtest.c gamelist.c && ./listtest DIR (an empty folder) */
#include <stdio.h>
#include <string.h>

#include "../gamelist.h"

static int bad;
static char path[600];

static void put(const char *text)
{
    FILE *f = fopen(path, "w");
    fputs(text, f);
    fclose(f);
}

static void file_is(const char *want, const char *what)
{
    char got[600] = "";
    FILE *f = fopen(path, "r");
    if (f) {
        got[fread(got, 1, sizeof got - 1, f)] = 0;
        fclose(f);
    }
    if (strcmp(got, want))
        printf("%s: the file holds\n%sexpected\n%s", what, got, want), bad = 1;
}

static void order_is(const gl_game *g, int n, int order, const char *want, const char *what)
{
    int list[8];
    char got[300] = "";
    for (int i = 0; i < n; i++)
        list[i] = i;
    gl_order(g, list, n, order);
    for (int i = 0; i < n; i++)
        strcat(strcat(got, g[list[i]].id), i < n - 1 ? " " : "");
    if (strcmp(got, want))
        printf("%s: %s, expected %s\n", what, got, want), bad = 1;
}

int main(int argc, char **argv)
{
    gl_game g[] = {
        { .id = "quake", .name = "Quake", .dir = "quake", .script = "run", .ready = 1 },
        { .id = "armagon", .name = "Quake Armagon", .dir = "quake", .script = "armagon", .ready = 1 },
        { .id = "rrootage", .name = "rRootage", .dir = "rrootage", .script = "run" },
        { .id = "mvc2", .name = "Marvel vs. Capcom 2", .dir = "mvc2", .script = "main", .ready = 1 },
        { .id = "abuse", .name = "Abuse", .dir = "abuse", .script = "run" },
    };
    int n = 5;
    if (argc != 2)
        return 2;

    order_is(g, n, GL_PLAYED, "abuse mvc2 quake armagon rrootage", "nothing played: by name, in any case");
    snprintf(path, sizeof path, "%s/played", argv[1]);
    gl_played_read(path, g, n);                 /* (not there yet) */
    put("quake armagon 500\nmvc2 main 9000\nnobody run 7\nquake run\nabuse run -4\n\nrrootage run 500\n");
    gl_played_read(path, g, n);
    order_is(g, n, GL_PLAYED, "mvc2 armagon rrootage abuse quake", "by the playing time, then by name");
    order_is(g, n, GL_NAME, "abuse mvc2 quake armagon rrootage", "A to Z");

    snprintf(path, sizeof path, "%s/favorites", argv[1]);
    put("later\nquake\n");
    gl_fav_read(path, g, n);
    if (!g[0].fav || g[1].fav)
        puts("favorites: not read"), bad = 1;
    g[0].fav = 0, g[3].fav = 1;
    if (!gl_fav_write(path, g, n))
        puts("favorites: not written"), bad = 1;
    file_is("later\nmvc2\n", "favorites, with one this version does not know");

    snprintf(path, sizeof path, "%s/added", argv[1]);
    gl_added(path, g, n);
    file_is("0 quake\n0 armagon\n0 mvc2\n", "added, the first time");
    g[4].ready = 1;
    gl_added(path, g, n);
    g[2].ready = 1;
    gl_added(path, g, n);
    file_is("0 quake\n0 armagon\n2 rrootage\n0 mvc2\n1 abuse\n", "added, one after the other");
    order_is(g, n, GL_ADDED, "rrootage abuse mvc2 quake armagon", "the last one added first");
    g[2].ready = 0, g[2].offline = 1, g[4].ready = 0;
    gl_added(path, g, n);
    file_is("0 quake\n0 armagon\n2 rrootage\n0 mvc2\n", "one's drive not connected, one deleted");
    g[4].ready = 1;
    gl_added(path, g, n);
    file_is("0 quake\n0 armagon\n2 rrootage\n0 mvc2\n3 abuse\n", "and installed again");
    order_is(g, n, GL_ADDED, "abuse mvc2 quake armagon rrootage", "a game that is not there last");

    remove(path);
    g[4].ready = 0;
    gl_added(path, g, n);
    g[2].ready = 1, g[2].offline = 0;
    gl_added(path, g, n);
    file_is("0 quake\n0 armagon\n0 rrootage\n0 mvc2\n", "the first time with a drive not connected, then with it");

    puts(bad ? "listtest: FAILED" : "listtest: ok");
    return bad;
}
