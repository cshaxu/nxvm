#ifndef APP_RUNOS_BOARD_DISPLAY_INTERFACE_H
#define APP_RUNOS_BOARD_DISPLAY_INTERFACE_H

#include "pci_interface.h"
#include "lib/types/atomic_interface.h"

#include "nxvm-hardware/chips/svga/svga_interface.h"

typedef struct app_runos_board_display {
    app_runos_board_pci_function pci;
    nxvm_hardware_chips_svga_device chip;
    struct nxvm_hardware_board_base_state *board;
    lib_u32 workspace, viewport;
    lib_bool armed, resizing;
    lib_u32 palette[256];
} app_runos_board_display;

lib_status app_runos_board_display_install(x86_core_base_machine_context *core, app_runos_board_pci_bus *bus,
    app_runos_board_display *display, lib_u32 *pixels, lib_u32 bytes);
void app_runos_board_display_viewport(app_runos_board_display *display, lib_u32 size);
void app_runos_board_display_reset(app_runos_board_display *display);
lib_bool app_runos_board_display_active(const app_runos_board_display *display);
lib_bool app_runos_board_display_raster(const app_runos_board_display *display, nxvm_hardware_chips_svga_raster *view);

#endif
