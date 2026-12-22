#ifndef RUNOS_BOARD_DISPLAY_H
#define RUNOS_BOARD_DISPLAY_H

#include "pci_interface.h"
#include "lib/types/atomic_interface.h"

#define RUNOS_FRAME_NS 16666667u
#define RUNOS_DISPLAY_BYTES (16u * 1024u * 1024u)
#define RUNOS_DISPLAY_WIDTH 1920u
#define RUNOS_DISPLAY_HEIGHT 1080u

typedef struct runos_surface {
    struct x86_nxvm_board_state *board;
    lib_u32 candidate[3];
    lib_u32 bank, period, pending, sequence;
    lib_u32 mode;
    lib_u32 workspace;
    lib_u32 viewport;
    x86_nxvm_board_pic_irq_source *interrupt;
    lib_bool armed;
    lib_u32 pitch, origin;
    lib_u32 palette[256];
    lib_u32 *pixels;
} runos_surface;

typedef struct runos_display {
    runos_pci_function pci;
    runos_surface chip;
} runos_display;

typedef struct runos_raster {
    const lib_u32 *pixels;
    const lib_u32 *palette;
    lib_u32 width, height, stride, format;
} runos_raster;

lib_status runos_display_install(x86_core_machine *core, runos_pci_bus *bus,
    runos_display *display, lib_u32 *pixels);
void runos_display_viewport(runos_display *display, lib_u32 size);
void runos_display_retrace(runos_display *display);
void runos_display_reset(runos_display *display);
lib_bool runos_display_active(const runos_display *display);
lib_bool runos_display_raster(const runos_display *display, runos_raster *view);

#endif
