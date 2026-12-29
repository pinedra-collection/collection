/* whether a file is the main.pak of Plants vs. Zombies' Game of the Year Edition, whichever language's or shop's: other
 * games of its maker have a main.pak too, and the game's first edition has none of the pictures for achievements and
 * the Zombatar. Every byte of it is XORed with F7h: C0 4A C0 BA, the version 0, then an entry a file: its flags (80h: the
 * end), its name's length, the name, its size (4 bytes) and its date (8) */
static int pvz_pak(const char *path)
{
    static const uint8_t head[8] = { 0xc0, 0x4a, 0xc0, 0xba, 0, 0, 0, 0 };
    FILE *f = fopen(path, "rb");
    int lawn = 0, goty = 0, c;
    if (!f)
        return 0;
    for (int i = 0; i < 8; i++)
        if (getc(f) != (head[i] ^ 0xf7)) {
            fclose(f);
            return 0;
        }
    while (!(lawn && goty) && (c = getc(f)) != EOF && !((c ^ 0xf7) & 0x80)) {
        char nm[256];
        int n = getc(f);
        if (n == EOF || (n ^= 0xf7, fread(nm, 1, (size_t)n, f) != (size_t)n) || fseek(f, 12, SEEK_CUR))
            break;
        for (int i = 0; i < n; i++)
            nm[i] = (char)tolower((uint8_t)nm[i] ^ 0xf7);
        nm[n] = 0;
        lawn |= !strcmp(nm, "properties\\lawnstrings.txt");
        goty |= strstr(nm, "zombatar") || strstr(nm, "achievement");
    }
    fclose(f);
    return lawn && goty;
}
