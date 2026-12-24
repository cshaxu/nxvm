#ifndef RUNOS_BOARD_DISPLAY_H
#define RUNOS_BOARD_DISPLAY_H

#include "pci_interface.h"
#include "lib/types/atomic_interface.h"

#include "x86-nxvm/chips/svga/svga_interface.h"

typedef struct runos_display {
    runos_pci_function pci;
    x86_svga chip;
    struct x86_nxvm_board_state *board;
    lib_u32 workspace, viewport;
    lib_bool armed;
    lib_u32 palette[256];
} runos_display;

lib_status runos_display_install(x86_core_machine *core, runos_pci_bus *bus,
    runos_display *display, lib_u32 *pixels);
void runos_display_viewport(runos_display *display, lib_u32 size);
void runos_display_reset(runos_display *display);
lib_bool runos_display_active(const runos_display *display);
lib_bool runos_display_raster(const runos_display *display, x86_svga_raster *view);

#endif
