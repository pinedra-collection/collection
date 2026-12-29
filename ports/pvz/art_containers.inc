/* Plants vs. Zombies' main.pak: every byte XORed with F7h. After its first 8 (C0 4A C0 BA, the version 0) an entry a file:
 * its flags (80h: the end of them), its name's length, the name, its size (4 bytes) and its date (8). The files follow
 * in the entries' order */
static uint8_t *pvz_entry(FILE *f, const char *name, size_t *n)
{
    long off = 0, at = -1;
    int c;
    if (fseek(f, 8, SEEK_SET))
        return NULL;
    while ((c = getc(f)) != EOF && !((c ^ 0xf7) & 0x80)) {
        uint8_t nm[256], e[12];
        int nl = getc(f);
        if (nl == EOF || (nl ^= 0xf7, fread(nm, 1, (size_t)nl, f) != (size_t)nl) || fread(e, 1, 12, f) != 12)
            return NULL;
        for (int i = 0; i < nl; i++)
            nm[i] ^= 0xf7;
        for (int i = 0; i < 4; i++)
            e[i] ^= 0xf7;
        unsigned len = rd32(e);
        if (len > (64u << 20) || off > 0x40000000)
            return NULL;
        if (at < 0 && name_eq((char *)nm, (size_t)nl, name))
            at = off, *n = len;
        off += (long)len;
    }
    if (c == EOF || at < 0)
        return NULL;
    uint8_t *r = read_at(f, ftell(f) + at, *n);
    for (size_t i = 0; r && i < *n; i++)
        r[i] ^= 0xf7;
    return r;
}
