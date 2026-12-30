#ifndef DLL_RUNOS_BOARD_DISPLAY_INTERFACE_H
#define DLL_RUNOS_BOARD_DISPLAY_INTERFACE_H

#include "pci_interface.h"
#include "transfer_interface.h"
#include "lib/types/atomic_interface.h"

#include "ibmpc-hardware/chips/svga/svga_interface.h"

typedef struct dll_runos_board_render {
    lib_u32 offset, pitch, bytes, rows, operand;
    lib_u32 source_pitch, source_width, source_height;
    dll_runos_board_stretch_clip clip;
    lib_bool opaque, linear;
} dll_runos_board_render;

typedef struct dll_runos_board_control {
    union {
        dll_runos_board_strip strip;
        lib_u8 draw_data[DLL_RUNOS_BOARD_DRAW_BYTES];
    };
    dll_runos_board_render render, prepared;
    lib_u16 prepared_count, prepared_accepted;
    dll_runos_board_pci_bus *bus;
    struct dll_runos_board_display *display;
    lib_u32 pending, mask, surface, scanout, next_surface, descriptor, completed, packets;
    lib_u32 lengths[DLL_RUNOS_BOARD_LONG_LIMIT], cursor, offered, accepted;
    lib_u32 next_descriptor, next_packets;
    lib_bool active, queued, gamma_enabled, posted;
    lib_bool sampled; /* Last 32-bit capture still covers all host writes. */
    lib_u32 ramp[DLL_RUNOS_BOARD_GAMMA_ENTRIES], staging[DLL_RUNOS_BOARD_GAMMA_ENTRIES];
} dll_runos_board_control;

typedef struct dll_runos_board_display {
    dll_runos_board_pci_function pci;
    /* Each movable MMIO route needs a distinct owner address. */
    dll_runos_board_control control;
    ibmpc_hardware_chips_svga_device chip;
    struct ibmpc_hardware_board_base_state *board;
    lib_u32 workspace, viewport, until_retrace_ns;
    lib_bool armed, resizing;
    lib_u32 palette[256];
} dll_runos_board_display;

const lib_u32 *dll_runos_board_display_gamma(const dll_runos_board_display *display);
lib_status dll_runos_board_control_install(dll_runos_board_pci_bus *bus, dll_runos_board_display *display);
lib_bool dll_runos_board_display_retrace(dll_runos_board_display *display);
void dll_runos_board_display_interrupt(dll_runos_board_display *display);
void dll_runos_board_display_ack(dll_runos_board_control *control, lib_u32 value);
void dll_runos_board_display_finish(dll_runos_board_display *display, lib_bool done);
lib_bool dll_runos_board_display_second(dll_runos_board_control *control);
void dll_runos_board_display_accept(dll_runos_board_control *control);
lib_bool dll_runos_board_display_follow(dll_runos_board_control *control);
void dll_runos_board_display_service(dll_runos_board_display *display);
lib_status dll_runos_board_display_install(x86_core_base_machine_context *core, dll_runos_board_pci_bus *bus,
    dll_runos_board_display *display, lib_u32 *pixels, lib_u32 bytes);
void dll_runos_board_display_viewport(dll_runos_board_display *display, lib_u32 size);
void dll_runos_board_display_reset(dll_runos_board_display *display);
lib_u32 dll_runos_board_display_origin(const dll_runos_board_display *display);
lib_bool dll_runos_board_display_active(const dll_runos_board_display *display);
lib_bool dll_runos_board_display_raster(const dll_runos_board_display *display, ibmpc_hardware_chips_svga_raster *view);

#endif
