#ifndef APP_RUNOS_BOARD_DISPLAY_INTERFACE_H
#define APP_RUNOS_BOARD_DISPLAY_INTERFACE_H

#include "pci_interface.h"
#include "lib/types/atomic_interface.h"

#include "nxvm-hardware/chips/svga/svga_interface.h"

enum {
    APP_RUNOS_BOARD_VIEWPORT = 1u,
    APP_RUNOS_BOARD_COMPLETE = 2u,
    APP_RUNOS_BOARD_FAULT = 4u,
    APP_RUNOS_BOARD_VSYNC = 8u
};

typedef struct app_runos_board_render {
    lib_u32 offset, pitch, bytes, rows, operand;
    lib_u32 source_pitch, source_width, source_height;
} app_runos_board_render;

/* One bounded draw extension, transferred immediately after its header. */
typedef struct app_runos_board_program {
    lib_u32 count;
    lib_u8 code[64][16];
} app_runos_board_program;

typedef struct app_runos_board_strip {
    app_runos_board_program vertex, pixel;
    lib_u32 constants[2][32][4];
    lib_u32 inputs[4][2][4];
    lib_u32 count;
    lib_u8 source, destination, operation, write_mask;
    lib_u8 cull, clip, blend, reserved;
    lib_u8 address_u, address_v, min_filter, mag_filter;
    lib_i32 scissor[4];
    lib_u32 x, y, width, height;
    float near_z, far_z;
    lib_u32 padding[3];
} app_runos_board_strip;

typedef struct app_runos_board_control {
    app_runos_board_strip strip;
    app_runos_board_render render;
    app_runos_board_pci_bus *bus;
    struct app_runos_board_display *display;
    lib_u32 pending, mask, surface, scanout, descriptor, completed, packets;
    lib_bool active, queued;
} app_runos_board_control;

typedef struct app_runos_board_display {
    app_runos_board_pci_function pci;
    /* Each movable MMIO route needs a distinct owner address. */
    app_runos_board_control control;
    nxvm_hardware_chips_svga_device chip;
    struct nxvm_hardware_board_base_state *board;
    lib_u32 workspace, viewport;
    lib_bool armed, resizing;
    lib_u32 palette[256];
} app_runos_board_display;

lib_status app_runos_board_control_install(app_runos_board_pci_bus *bus, app_runos_board_display *display);
lib_bool app_runos_board_display_retrace(app_runos_board_display *display);
void app_runos_board_display_interrupt(app_runos_board_display *display);
void app_runos_board_display_finish(app_runos_board_display *display, lib_bool done);
void app_runos_board_display_service(app_runos_board_display *display);
lib_status app_runos_board_display_install(x86_core_base_machine_context *core, app_runos_board_pci_bus *bus,
    app_runos_board_display *display, lib_u32 *pixels, lib_u32 bytes);
void app_runos_board_display_viewport(app_runos_board_display *display, lib_u32 size);
void app_runos_board_display_reset(app_runos_board_display *display);
lib_u32 app_runos_board_display_origin(const app_runos_board_display *display);
lib_bool app_runos_board_display_active(const app_runos_board_display *display);
lib_bool app_runos_board_display_raster(const app_runos_board_display *display, nxvm_hardware_chips_svga_raster *view);

#endif
