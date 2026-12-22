#ifndef RUNOS_BOARD_DISPLAY_H
#define RUNOS_BOARD_DISPLAY_H

#include "pci_interface.h"
#include "ddc_interface.h"

#define RUNOS_FRAME_NS 16666667u
#define RUNOS_DISPLAY_BYTES (8u * 1024u * 1024u)
#define RUNOS_DISPLAY_WIDTH 1280u
#define RUNOS_DISPLAY_HEIGHT 1024u

typedef struct runos_rage {
    lib_u32 words[1024];
    lib_u32 palette[256];
    lib_u16 write_index, read_index;
    lib_bool native_palette;
    runos_ddc monitor;
    lib_u32 column, row;
    lib_u64 (*raster_time)(void *clock);
    void *clock;
    lib_u32 *pixels;
} runos_rage;

typedef struct runos_display {
    runos_pci_function pci;
    runos_rage chip;
} runos_display;

typedef struct runos_cursor {
    const lib_u8 *bits;
    lib_u32 x, y, skip, rows;
    lib_u32 color[2];
} runos_cursor;

typedef struct runos_video_plane {
    const lib_u8 *y, *u, *v;
    lib_u32 left, top, right, bottom;
    lib_u32 width, height, pitch, dx, dy;
    lib_u32 key, mask;
} runos_video_plane;

typedef struct runos_raster {
    const lib_u32 *pixels;
    const lib_u32 *palette;
    lib_u32 width, height, stride, format;
    runos_cursor cursor;
    runos_video_plane video;
} runos_raster;

lib_status runos_display_install(x86_core_machine *core, runos_pci_bus *bus,
    runos_display *display, lib_u32 *pixels);
void runos_display_reset(runos_display *display);
lib_bool runos_display_active(const runos_display *display);
lib_bool runos_display_raster(const runos_display *display, runos_raster *view);
void runos_rage_draw(runos_rage *chip, lib_u32 offset);

#endif
