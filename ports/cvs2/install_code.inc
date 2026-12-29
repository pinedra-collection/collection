/* not a disc of the first Capcom vs. SNK or of Pro, which these rules leave alone ("Capcom vs. SNK" is in all three
 * names): by its name, a sheet by its header too (Capcom vs. SNK 2's own, T-1249M, is its whatever its name) */
static int cvs2_disc(const char *path)
{
    const char *name = strrchr(path, '/'), *dot = strrchr(path, '.');
    if (dot && (!strcasecmp(dot, ".gdi") || !strcasecmp(dot, ".cue")) && dc_disc(path, "T1249M", ""))
        return 1;
    return cvs_named(name ? name + 1 : path) < 0 && install_cvs_disc(path) < 0;
}
