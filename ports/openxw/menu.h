#pragma once
#include "xw_runtime/config/settings.h"
int editions_has_cd(void);
const char *editions_next(const char *current, int direction);
int editions_open(const char *root, const char *user, int check, int (*play)(int), int skip);
#define XW_HEIGHT_KEY "pinedra.output_height"
void menu_load_output(void);
#define XW_MODERN_KEY "pinedra.modern"
#define XW_MIPMAPS_KEY "pinedra.mipmaps"
#define XW_ASSET_FILTER_KEY "pinedra.filter_2d_assets"
int menu_asset_filter(void);
int menu_apply(const XwSettings *draft, int save, int modern, char *error, size_t capacity);
int menu_input(const AeronInputSnapshot *in);
int menu_draw(void);
int menu_open(void);
int menu_seed_effects(char *error, size_t capacity);
void menu_load_effects(void);
void menu_request(void);
#ifdef XW_CAPTURE
void test_menu_input(AeronInputSnapshot *in);
void test_menu_frame(int ui);
int test_menu_done(void);
#endif
