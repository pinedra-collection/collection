#pragma once
enum { PANEL_ROWS=10 };
enum { PAGE_GAME=0, PAGE_VIDEO, PAGE_AUDIO, PAGE_PAD, PAGE_KEYS, PAGE_MOUSE };
typedef struct { char label[80], value[96]; } PanelRow;
typedef struct {
    int page, selected, first, count;
    PanelRow rows[PANEL_ROWS];
    char status[32], help[128], footer[96], prompt[80], detail[128], hint[80];
} Panel;
void panel_paint(const Panel *panel);
void panel_present(int changed, int cursor, int x, int y);
