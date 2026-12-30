/* looktest.c - install_changed (install.c itself, included): what makes the Games page read the install folder again, and
 * that the scans between install_hold and install_release give what each gives alone.
 *
 *     looktest ROOT (an empty folder) */
#include "../install.c"
#include <utime.h>

static int bad;
static char root[600];

static void is(const char *what, int got, int want)
{
    if (got != want)
        printf("%s: %d, not %d\n", what, got, want), bad = 1;
}

static void put(const char *rel, const char *text, long age)
{
    char p[1000];
    snprintf(p, sizeof p, "%s/%s", root, rel);
    FILE *f = fopen(p, "ab");
    if (!f || fputs(text, f) < 0 || fclose(f)) {
        printf("%s cannot be written\n", p);
        exit(1);
    }
    struct utimbuf t = { time(NULL) - age, time(NULL) - age };
    utime(p, &t);
}

static void dir(const char *rel, long age)
{
    char p[1000];
    snprintf(p, sizeof p, "%s/%s", root, rel);
    mkdir(p, 0755);
    struct utimbuf t = { time(NULL) - age, time(NULL) - age };
    utime(p, &t);
}

static void scan(void)
{
    static inst_plan p;
    install_scan(root, "quake", "quake", &p);
    install_free(&p);
}

int main(int argc, char **argv)
{
    if (argc < 2)
        return 2;
    snprintf(root, sizeof root, "%s", argv[1]);
    char usbs[700];
    snprintf(usbs, sizeof usbs, "%s/usb", root);
    usb_base = usbs;
    dir("install", 1000), dir("install/game", 1000), dir("usb0", 1000), dir("usb0/mygame", 1000), dir("usb0", 1000);
    put("install/game/old.dat", "old", 5000);
    dir("install/game", 1000), dir("install", 1000);
    is("not read yet", install_changed(root), 1);
    scan();
    is("nothing changed", install_changed(root), 0);
    is("asked again", install_changed(root), 0);
    put("install/game/new.dat", "a", 5);
    is("a file came", install_changed(root), 1);
    dir("install/game", 900);
    scan();
    is("read again", install_changed(root), 0);
    put("install/game/new.dat", "b", 5);
    dir("install/game", 900);
    is("a young file grew", install_changed(root), 1);
    scan();
    put("usb0/mygame/x.dat", "x", 5);
    is("a file on the USB drive", install_changed(root), 1);
    dir("usb0/mygame", 900);
    sleep((unsigned)USB_KEEP + 1);
    scan();
    is("the USB drive read again", install_changed(root), 0);
    dir("usb1", 1000);
    is("another USB drive", install_changed(root), 1);
    dir("install/game", 1);
    sleep((unsigned)USB_KEEP + 1);
    scan();
    dir("install/game", 0);
    scan();
    is("a folder as young as the reading", install_changed(root), 1);

    /* held: one reading for all, and dropped after it */
    install_hold();
    scan();
    int n = nfl;
    is("kept while held", n > 0, 1);
    put("install/game/late.dat", "c", 5);
    scan();
    is("not read again while held", nfl, n);
    install_release();
    is("dropped", nfl, 0);
    scan();
    if (!bad)
        printf("looktest: ok\n");
    return bad;
}
