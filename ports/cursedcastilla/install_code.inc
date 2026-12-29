/* whether a data.win is that build's. GameMaker's data starts with the chunk GEN8, which holds the game's number and
 * the time it was built: read from the file's first bytes, so the looks into the install folder cost nothing (the
 * SHA-256 of its 104 MB takes the MiSTer seven seconds) */
static int cursed_win(const char *path)
{
    /* "FORM", its length, "GEN8", its length, the chunk: the game's number at 20, the time at 92 */
    static const unsigned char GAME[4] = { 0x8b, 0xc3, 0x58, 0x2c }, BUILT[8] = { 0x36, 0x0e, 0x01, 0x58, 0, 0, 0, 0 };
    unsigned char h[116];
    FILE *f = fopen(path, "rb");
    int ok = f && fread(h, 1, sizeof h, f) == sizeof h;
    if (f)
        fclose(f);
    return ok && !memcmp(h, "FORM", 4) && !memcmp(h + 8, "GEN8", 4) && !memcmp(h + 36, GAME, 4) &&
           !memcmp(h + 108, BUILT, 8);
}
