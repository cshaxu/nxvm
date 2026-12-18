#ifndef RUNOS_BOARD_DISPLAY_H
#define RUNOS_BOARD_DISPLAY_H

#include "pci_interface.h"

#define RUNOS_DISPLAY_BYTES (4u * 1024u * 1024u)
#define RUNOS_DISPLAY_WIDTH 800u
#define RUNOS_DISPLAY_HEIGHT 600u

/* Mode 0 retains VGA. Mode 1 scans out packed X8R8G8B8, top row first. */
typedef struct runos_display {
    runos_pci_function pci;
    lib_u32 *pixels;
    lib_u32 mode;
} runos_display;

lib_status runos_display_install(x86_core_machine *core, runos_pci_bus *bus,
    runos_display *display, lib_u32 *pixels);
lib_bool runos_display_active(const runos_display *display);

#endif
