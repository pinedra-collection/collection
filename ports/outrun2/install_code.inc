/* OutRun 2: what the keys of port.toml can't tell. A disc's sheet, whatever its name (disc.gdi is what most are called), is
 * OutRun 2's by its header's title: the converter's other game has the same product number and version. And the PS2 disc's
 * image by its volume's name and its program's, which is the European disc's alone */
static int outrun2_disc(const char *sheet)
{
    char p[PATHLEN], t[16] = "";
    const char *e = strrchr(sheet, '/');
    snprintf(p, sizeof p, "%.*s/track03.iso", e ? (int)(e - sheet) : 1, e ? sheet : ".");
    FILE *f = dc_disc(sheet, "ORC2CDC", "") || dc_disc(sheet, "ORC2CDC-C", "") ? fopen(p, "rb") : NULL;
    int ok = f && fseek(f, 0x80, SEEK_SET) == 0 && fread(t, 1, 9, f) == 9 && !strcmp(t, "OUTRUN DC");
    if (f)
        fclose(f);
    return ok;
}
static int outrun2_ps2(const char *path)
{
    unsigned char h[2048];
    FILE *f = fopen(path, "rb");
    int ok = f && fseek(f, 16 * 2048, SEEK_SET) == 0 && fread(h, 1, sizeof h, f) == sizeof h && !memcmp(h + 1, "CD001", 5) &&
             !memcmp(h + 8, "PLAYSTATION", 11) && !memcmp(h + 40, "OUTRUNC2C", 9);
    /* the root folder's first sector, as ps2make looks at it */
    off_t root = ok ? (off_t)(h[158] | h[159] << 8 | h[160] << 16 | (unsigned)h[161] << 24) * 2048 : 0;
    ok = ok && fseeko(f, root, SEEK_SET) == 0 && fread(h, 1, sizeof h, f) == sizeof h && memmem(h, sizeof h, "SLES_539.98", 11);
    if (f)
        fclose(f);
    return ok;
}
