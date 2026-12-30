#include <unistd.h>
#include "menu.h"
#include "gl98.h"
#include "xw_app/installation.h"
#include "xw_runtime/config/config.h"
#include "xw_runtime/storage/storage.h"
#include <stdio.h>
#include <string.h>

// The host owns all available installations for the entire process. The engine pins
// its choice at mission selection and releases it after the debrief.
static XwInstallationSet games;

// The floppy-only adapter aliases its assets to the CD frontend. Only an
// actual CD is a selectable 1994 flight engine.
int editions_has_cd(void) { return games.xw94.vfs != NULL; }

static const char *flights[3];
static int count;

const char *editions_next(const char *current, int direction)
{
    for (int i = 0; i < count; ++i)
        if (!strcmp(current, flights[i]))
            return flights[(i + count + direction) % count];
    return flights[count - 1];
}

static int probe(XwInstallation *game, XwGameVersion version, const char *root, const char *suffix)
{
    char path[2048], error[512] = {0};
    if (snprintf(path, sizeof path, "%s%s", root, suffix) >= (int)sizeof path) return 0;
    if (!XwInstallation_Open(game, version, path, error, sizeof error)) {
        if (*suffix && !access(path, F_OK))
            fprintf(stderr, "OpenXW: %s: %s\n", path, error);
        return 0;
    }
    fprintf(stderr, "OpenXW: validated %d installation at %s\n", XwGameVersion_Year(version), game->root);
    return 1;
}

int editions_open(const char *root, const char *user, int check, int (*play)(int), int skip)
{
    int win = probe(&games.xw98, XW_GAME_VERSION_98, root, "") ||
              probe(&games.xw98, XW_GAME_VERSION_98, root, "/1998");
    int cd = probe(&games.xw94, XW_GAME_VERSION_94, root, "/1994") ||
             (!win && probe(&games.xw94, XW_GAME_VERSION_94, root, ""));
    int floppy = probe(&games.xw93, XW_GAME_VERSION_93, root, "/1993") ||
                 (!win && !cd && probe(&games.xw93, XW_GAME_VERSION_93, root, ""));
    count = 0;
    if (floppy) flights[count++] = "xw93";
    if (cd) flights[count++] = "xw94";
    if (win) flights[count++] = "xw98";
    if (!count) {
        fprintf(stderr, "OpenXW: need 1993 B-Wing, 1994 CD or 1998 data under %s\n", root);
        XwInstallation_CloseSet(&games);
        return 1;
    }
    int dos = floppy || cd;
    const char *resources = win ? (dos ? "resources-both" : "resources") :
                                  (cd ? "resources94" : "resources93");
    char error[1024] = {0};
    int status = 1;
    AeronVfs *vfs = AeronVfs_Create(&(AeronVfsConfig){
        .resource_root = resources, .user_root = user, .asset_root = win ? games.xw98.root : cd ? games.xw94.root : games.xw93.root });
    if (!vfs) goto done;
    XwStorage_Bind(vfs);
    // The floppy adapter uses Landru's DOS frontend and music reader.
    XwStorage_BindInstallations(games.xw93.vfs, cd ? games.xw94.vfs : games.xw93.vfs, games.xw98.vfs);
    if (!XwConfig_Load(vfs, error, sizeof error)) goto done;
    if (XwStorage_ProbeVfs(vfs, AERON_VFS_ROOT_USER, "config.yaml") == 0 &&
        !menu_seed_effects(error, sizeof error)) goto done;
    XwSettings settings = *XwConfig_Settings();
    // Resolve stale selections without overwriting a user's config on probe.
    const char *flight = editions_next(settings.flight_version, 0);
    if (strcmp(settings.flight_version, flight))
        strcpy(settings.flight_version, flight);
    if (!dos || !win) {
        strcpy(settings.frontend_version, win ? "xw98" : "xw94");
        strcpy(settings.inflight_frontend_version, "frontend");
        if (!dos) strcpy(settings.music.arrangement, "windows");
    }
    if (memcmp(&settings, XwConfig_Settings(), sizeof settings) &&
        !menu_apply(&settings, 0, -1, error, sizeof error)) goto done;
    fprintf(stderr, "OpenXW: requested flight %s, frontend %s\n",
            settings.flight_version, settings.frontend_version);
    menu_load_output();
    menu_load_effects();
    gl98_set_asset_filter(menu_asset_filter());
    gl98_set_modern(AeronConfigFile_GetBool(XwConfig_UserDocument(), XW_MODERN_KEY, 1));
    status = check ? 0 : play(skip);
done:
    if (*error) fprintf(stderr, "OpenXW: %s\n", error);
    XwConfig_Shutdown();
    XwStorage_Bind(NULL);
    AeronVfs_Destroy(vfs);
    XwInstallation_CloseSet(&games);
    return status;
}
