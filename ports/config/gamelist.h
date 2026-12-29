/* gamelist.h - The Games page's list: its order, the favorites, the playing time and when a game was added, with the files
 * they are kept in. No drawing: checked on a PC (tests/listtest.c). */
#ifndef GAMELIST_H
#define GAMELIST_H

typedef struct {
    const char *id, *name;
    const char *dir, *script;   /* what starts it (cores.txt): the playing time goes by them */
    int ready, offline;         /* it can be played; its files are on a drive that is not connected */
    int fav;
    long played;                /* seconds */
    long added;                 /* a number that grows with each game added; 0 there before the first count, or not there */
} gl_game;

enum { GL_PLAYED, GL_NAME, GL_ADDED };          /* the orders */

/* the N entries of LIST (places in G) in that order. What is equal in it, the games never played for one, by name */
void gl_order(const gl_game *g, int *list, int n, int order);

/* settings/played, which the daemon writes: "DIR SCRIPT SECONDS" a line */
void gl_played_read(const char *path, gl_game *g, int n);

/* settings/favorites: an id a line. A line of a game this version does not know stays. gl_fav_write: 0 when it could not
 * be written */
void gl_fav_read(const char *path, gl_game *g, int n);
int gl_fav_write(const char *path, const gl_game *g, int n);

/* settings/added: "NUMBER ID" a line. The games ready now that are not in it get the next number, all the same one, those
 * whose files have gone leave it. The first time everything there, on a drive
 * that is not connected too, gets 0: nobody knows what came when. Written only when
 * something changed */
void gl_added(const char *path, gl_game *g, int n);

#endif
