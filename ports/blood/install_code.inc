/* whether a data.z is the One Unit Whole Blood CD's: an InstallShield 3 archive (13 5D 65 8C 3A 01 02 00, the place
 * of its table at 41, the table to the file's end) whose table names BLOOD.RFF. Every InstallShield CD of those
 * years has a data.z, so the name alone does not tell */
static int blood_dataz(const char *path)
{
    static const unsigned char SIG[8] = { 0x13, 0x5d, 0x65, 0x8c, 0x3a, 0x01, 0x02, 0x00 };
    unsigned char h[51], *t = NULL;
    FILE *f = fopen(path, "rb");
    int ok = 0;
    if (!f)
        return 0;
    if (fread(h, 1, sizeof h, f) == sizeof h && !memcmp(h, SIG, 8) && !fseek(f, 0, SEEK_END)) {
        long end = ftell(f), toc = (long)(h[41] | h[42] << 8 | h[43] << 16 | (unsigned long)h[44] << 24);
        long n = end - toc;
        if (toc >= 51 && n >= 9 && n <= 1 << 20 && !fseek(f, toc, SEEK_SET) && (t = malloc((size_t)n)) &&
            fread(t, 1, (size_t)n, f) == (size_t)n)
            for (long i = 0; !ok && i + 9 <= n; i++)
                ok = !strncasecmp((const char *)t + i, "BLOOD.RFF", 9);
    }
    free(t);
    fclose(f);
    return ok;
}
