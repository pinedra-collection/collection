/* art.h - a game's picture for Pinedra Collection's Games page, made from the game's own files on the
 * card: its title screen, menu background or logo, as the game itself shows them. Nothing of the
 * games comes with Pinedra; a game without its files has no picture (art.c). */
#ifndef PND_ART_H
#define PND_ART_H

#include <stdint.h>

#define ART_W 512                       /* the picture: 4:3, as the games' screens */
#define ART_H 384

/* the picture of the game ID (config.c's GAMES) whose files lie below DIR, into rgba (ART_W x
 * ART_H x 4, opaque); 0 when none of its pieces is found. Reads the card: call it off the drawing
 * thread */
int art_make(const char *dir, const char *id, uint8_t *rgba);

/* the same through a folder of kept pictures, CACHE (made when missing): one made from the same
 * files (their sizes and times) is read from there, else it is made and kept (ID.art: a line with
 * what it was made from, then a JPEG); 0 when none */
int art_get(const char *cache, const char *dir, const char *id, uint8_t *rgba);

/* the same, its files in DIR or else in ALT (a game's data folder, then its package folder) */
int art_get2(const char *cache, const char *dir, const char *alt, const char *id, uint8_t *rgba);

/* whether art_make knows a picture for ID at all */
int art_known(const char *id);
/* the address of the title screen libretro-thumbnails has for a game whose own files may give no picture,
 * NULL none (its picture: ID@thumb from that file, downloaded as ID.png into a folder) */
const char *art_thumb(const char *id);

#endif
