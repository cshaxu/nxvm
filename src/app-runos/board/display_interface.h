#ifndef RUNOS_BOARD_DISPLAY_H
#define RUNOS_BOARD_DISPLAY_H

#include "pci_interface.h"
#include "lib/types/atomic_interface.h"

#include "nxvm-hardware/chips/svga/svga_interface.h"

typedef struct runos_display {
    runos_pci_function pci;
    nxvm_hardware_chips_svga_device chip;
    struct nxvm_hardware_board_base_state *board;
    lib_u32 workspace, viewport;
    lib_bool armed;
    lib_u32 palette[256];
} runos_display;

lib_status runos_display_install(x86_core_base_machine_context *core, runos_pci_bus *bus,
    runos_display *display, lib_u32 *pixels);
void runos_display_viewport(runos_display *display, lib_u32 size);
void runos_display_reset(runos_display *display);
lib_bool runos_display_active(const runos_display *display);
lib_bool runos_display_raster(const runos_display *display, nxvm_hardware_chips_svga_raster *view);

#endif
