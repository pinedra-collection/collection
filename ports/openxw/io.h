#pragma once
#include <aeron/input.h>
#include <aeron/render.h>

int io_init(int width, int height);
int io_resize(int width, int height);
void io_shutdown(void);
int io_events(AeronInputSnapshot *input);
int io_present(void);
void io_menu_timing(int active);
int io_layer(const AeronPixelLayerDesc *layer);
int io_warp(int x, int y);
int io_relative(int enabled);
int io_audio(void (*callback)(void *, uint8_t *, int), void *data);
void io_close_audio(void);
int io_pause(int paused);
int io_test(void);
