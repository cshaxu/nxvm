#ifndef APP_RUNOS_BOARD_DISPLAY_INTERFACE_H
#define APP_RUNOS_BOARD_DISPLAY_INTERFACE_H

#include "pci_interface.h"
#include "transfer_interface.h"
#include "lib/types/atomic_interface.h"

#include "ibmpc-hardware/chips/svga/svga_interface.h"

typedef struct app_runos_board_render {
    lib_u32 offset, pitch, bytes, rows, operand;
    lib_u32 source_pitch, source_width, source_height;
    app_runos_board_stretch_clip clip;
    lib_bool opaque, linear;
} app_runos_board_render;

/* Byte ranges relative to each packed primary. Horizontal bounds
 * require the same row layout and no wrap at the end of a line. */
typedef struct app_runos_board_damage {
    lib_u32 bytes;
    lib_u16 current, padding;
    lib_u32 pitch;
    lib_u32 first[2], end[2], left[2], right[2];
} app_runos_board_damage;

static inline void app_runos_board_written(app_runos_board_damage *damage,
    lib_u32 offset, lib_u32 pitch, lib_u32 width, lib_u32 rows)
{
    if (!damage->bytes || offset >= 2u * damage->bytes + damage->padding) return;
    const lib_u32 limit = offset + (rows - 1u) * pitch + width;
    for (unsigned i = 0; i < 2; ++i) {
        const lib_u32 base = i * (damage->bytes + damage->padding);
        if (offset >= base + damage->bytes || limit <= base) continue;
        const lib_u32 first = offset > base ? offset - base : 0;
        const lib_u32 end = limit < base + damage->bytes ? limit - base : damage->bytes;
        const lib_u32 column = first % damage->pitch;
        const lib_bool aligned = offset >= base && (rows == 1u || pitch == damage->pitch) &&
            width <= damage->pitch - column;
        const lib_u32 left = aligned ? column : 0;
        const lib_u32 right = aligned ? column + width : damage->pitch;
        if (first < damage->first[i]) damage->first[i] = first;
        if (end > damage->end[i]) damage->end[i] = end;
        if (left < damage->left[i]) damage->left[i] = left;
        if (right > damage->right[i]) damage->right[i] = right;
    }
}

typedef struct app_runos_board_control {
    union {
        app_runos_board_strip strip;
        lib_u8 draw_data[APP_RUNOS_BOARD_DRAW_BYTES];
    };
    app_runos_board_render render, prepared;
    lib_u16 prepared_count, prepared_accepted;
    app_runos_board_pci_bus *bus;
    struct app_runos_board_display *display;
    lib_u32 pending, mask, surface, scanout, next_surface, descriptor, completed, packets;
    lib_u32 lengths[APP_RUNOS_BOARD_LONG_LIMIT], cursor, offered, accepted;
    lib_u32 next_descriptor, next_packets;
    lib_bool active, queued, gamma_enabled, posted;
    app_runos_board_damage damage;
    lib_bool sampled; /* Last 32-bit capture still covers all host writes. */
    lib_u32 ramp[APP_RUNOS_BOARD_GAMMA_ENTRIES], staging[APP_RUNOS_BOARD_GAMMA_ENTRIES];
} app_runos_board_control;

typedef struct app_runos_board_display {
    app_runos_board_pci_function pci;
    /* Each movable MMIO route needs a distinct owner address. */
    app_runos_board_control control;
    ibmpc_hardware_chips_svga_device chip;
    struct ibmpc_hardware_board_base_state *board;
    lib_u32 workspace, viewport, until_retrace_ns;
    lib_bool armed, resizing;
    lib_u32 palette[256];
} app_runos_board_display;

const lib_u32 *app_runos_board_display_gamma(const app_runos_board_display *display);
lib_status app_runos_board_control_install(app_runos_board_pci_bus *bus, app_runos_board_display *display);
lib_bool app_runos_board_display_retrace(app_runos_board_display *display);
void app_runos_board_display_interrupt(app_runos_board_display *display);
void app_runos_board_display_ack(app_runos_board_control *control, lib_u32 value);
void app_runos_board_display_finish(app_runos_board_display *display, lib_bool done);
lib_bool app_runos_board_display_second(app_runos_board_control *control);
void app_runos_board_display_accept(app_runos_board_control *control);
lib_bool app_runos_board_display_follow(app_runos_board_control *control);
void app_runos_board_display_service(app_runos_board_display *display);
lib_status app_runos_board_display_install(x86_core_base_machine_context *core, app_runos_board_pci_bus *bus,
    app_runos_board_display *display, lib_u32 *pixels, lib_u32 bytes);
void app_runos_board_display_viewport(app_runos_board_display *display, lib_u32 size);
void app_runos_board_display_reset(app_runos_board_display *display);
lib_u32 app_runos_board_display_origin(const app_runos_board_display *display);
lib_bool app_runos_board_display_active(const app_runos_board_display *display);
lib_bool app_runos_board_display_raster(const app_runos_board_display *display, ibmpc_hardware_chips_svga_raster *view);

#endif
