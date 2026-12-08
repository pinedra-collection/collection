#ifndef TR1PSX_H
#define TR1PSX_H
#define TR1PSX_PATH 4096
typedef struct {
    int count;
    char name[99][256];
} tr1psx_files;

/* Check the retail USA layout and boot executable before offering an import. */
int tr1psx_is_cue(const char *cue);
int tr1psx_is_raw_probe(const char *path); /* first CD frames from chdman extractraw */

/* Extract into private staging directories FMV, DELDATA and audio/1. NULL on success. */
const char *tr1psx_extract(const char *cue, const char *out, tr1psx_files *files, void (*report)(const char *name));
#endif
