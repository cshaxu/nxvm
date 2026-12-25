#include "lib/types/atomic_interface.h"
#include "driver_interface.h"
#include "../firmware/firmware_interface.h"
#include "lib/types/file_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"
#include "nxvm-hardware/adapter/frame_interface.h"

/* SeaVGABIOS mode 3 drives nine dots per cell, including the line graphics
 * extension. Publish the actual 720x400 indexed raster through normal VGA
 * frame conversion. Console continues to consume the original cells. */
static void app_runos_machine_mode3_pixels(nxvm_hardware_chips_video_snapshot *screen)
{
    const lib_u8 *font = app_runos_firmware_vga_font16();
    screen->kind = NXVM_HARDWARE_CHIPS_VIDEO_KIND_TEXT_PIXELS;
    screen->pixel_width = screen->columns * 9u;
    screen->pixel_height = screen->rows * 16u;
    lib_u8 *dot = screen->pixels;
    for (lib_u32 y = 0; y < screen->pixel_height; ++y) {
        const lib_u32 scan = y % 16u;
        const lib_u32 row = y / 16u;
        const lib_bool cursor = screen->cursor_visible && row == screen->cursor_y &&
            scan >= screen->cursor_top && scan <= screen->cursor_bottom;
        for (lib_u32 x = 0; x < screen->columns; ++x) {
            const lib_u32 cell = row * NXVM_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS + x;
            const lib_u8 glyph = screen->characters[cell], attr = screen->attributes[cell];
            const lib_u8 bits = font[glyph * 16u + scan];
            lib_u32 dots = bits << 1u;
            if (glyph >= 0xc0u && glyph <= 0xdfu) dots |= bits & 1u;
            if (cursor && x == screen->cursor_x) dots = 0x1ffu;
            for (lib_u32 mask = 0x100u; mask; mask >>= 1u)
                *dot++ = (dots & mask) ? attr & 15u : attr >> 4u;
        }
    }
}

static lib_bool app_runos_machine_indexed_current(app_runos_machine_engine *engine, lib_bool window)
{
    nxvm_hardware_chips_video_snapshot_observation observation;
    return engine->indexed_window == window &&
        nxvm_hardware_board_base_observe_display_snapshot(engine->board, LIB_TRUE,
            engine->indexed_generation, &observation) == LIB_STATUS_OK &&
        !observation.capture_required;
}

static void app_runos_machine_remember_indexed(app_runos_machine_engine *engine, lib_bool view)
{
    nxvm_hardware_chips_video_snapshot_observation observation;
    if (nxvm_hardware_board_base_observe_display_snapshot(engine->board, LIB_FALSE, 0u,
            &observation) != LIB_STATUS_OK || !observation.generation_reliable) return;
    engine->indexed_frame = LIB_TRUE;
    engine->indexed_generation = observation.generation;
    engine->indexed_window = view;
}

static lib_status app_runos_machine_frame_error(app_runos_machine_engine *engine, const char *stage, lib_status status)
{
    (void)lib_c_snprintf(engine->failure, sizeof(engine->failure),
        "%s status %d mode %08X pitch %u origin %u after linear %d",
        stage, status, nxvm_hardware_chips_svga_read(&engine->display.chip, 0), nxvm_hardware_chips_svga_read(&engine->display.chip, 4),
        nxvm_hardware_chips_svga_read(&engine->display.chip, 8), engine->linear_presented);
    return status;
}

/* The executor owns the snapshot. Native presentation includes cursor changes. */
lib_status app_runos_machine_capture(void *context, kvm_types_window_frame_storage *window,
    lib_bool *produced)
{
    static nxvm_hardware_chips_video_snapshot snapshot;
    app_runos_machine_engine *engine = context;
    *produced = LIB_FALSE;
    const lib_bool retrace = engine->clock.target_ticks >= engine->clock.next_video;
    if (!app_runos_machine_frame_due(&engine->clock, engine->display.chip.period)) return LIB_STATUS_OK;
    if (retrace) nxvm_hardware_chips_svga_retrace(&engine->display.chip);
    nxvm_hardware_chips_svga_raster raster;
    if (engine->host && app_runos_board_display_raster(&engine->display, &raster)) {
        engine->clock.vga_retry = 0;
        engine->indexed_frame = LIB_FALSE;
        if (raster.palette) {
            const lib_status copy = nxvm_hardware_board_base_copy_vga_palette(engine->board,
                engine->display.palette);
            if (copy != LIB_STATUS_OK) return app_runos_machine_frame_error(engine, "palette", copy);
        }
        lib_status status = app_runos_machine_scanout(&engine->previous,
            window, &raster, produced);
        if (status != LIB_STATUS_OK) return app_runos_machine_frame_error(engine, "scanout", status);
        engine->linear_presented = LIB_TRUE;
        return status;
    }
    /* NT5 briefly restores VGA text between graphics modes. Keep the
     * adaptive window (and its placement) alive across that handoff. */
    const lib_bool view = lib_atomic_i32_load_explicit(&engine->window, LIB_MEMORY_ORDER_ACQUIRE) ||
        engine->display.armed;
    const lib_bool refresh = engine->indexed_frame;
    if (refresh && app_runos_machine_indexed_current(engine, view)) return LIB_STATUS_OK;
    engine->indexed_frame = LIB_FALSE;
    lib_status status = nxvm_hardware_board_base_capture_display_snapshot(engine->board, &snapshot);
    if (app_runos_machine_vga_transition(&engine->clock, status)) return LIB_STATUS_OK;
    if (status != LIB_STATUS_OK) return app_runos_machine_frame_error(engine, "VGA snapshot", status);
    const lib_bool pixels = engine->host && snapshot.kind == NXVM_HARDWARE_CHIPS_VIDEO_KIND_TEXT &&
        snapshot.columns == 80u && snapshot.rows == 25u && view;
    if (!refresh && !engine->linear_presented && pixels == engine->window_presented && !snapshot.buffer_changed && !(engine->host && snapshot.cursor_changed))
        return LIB_STATUS_OK;
    if (!engine->host && snapshot.kind != NXVM_HARDWARE_CHIPS_VIDEO_KIND_TEXT) return LIB_STATUS_OK;
    if (pixels) app_runos_machine_mode3_pixels(&snapshot);
    status = nxvm_hardware_adapter_frame_from_display(&snapshot, 0u, window);
    if (status == LIB_STATUS_OK) {
        if (engine->host && (snapshot.kind == NXVM_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16 ||
                snapshot.kind == NXVM_HARDWARE_CHIPS_VIDEO_KIND_VGA_320X200X256))
            app_runos_machine_remember_indexed(engine, view);
        engine->window_presented = pixels;
        if (engine->linear_presented) kvm_base_window_frame_release(&engine->previous);
        engine->linear_presented = LIB_FALSE;
    }
    else return app_runos_machine_frame_error(engine, "VGA frame", status);
    *produced = LIB_TRUE;
    return LIB_STATUS_OK;
}

void app_runos_machine_print_frame(void *context, const kvm_types_window_frame *frame)
{
    (void)context;
    if (!frame->text) return; /* The pipe reports text, never graphics. */
    const kvm_types_text_frame *text = frame->text;
    for (lib_u32 i = 0; i < text->text_rows; ++i) {
        char line[NXVM_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS + 1u];
        lib_u32 count = 0;
        for (lib_u32 j = 0; j < text->text_columns; ++j) {
            const lib_u8 value = (lib_u8)kvm_base_text_symbol(text->cells[i * text->stride + j]);
            line[j] = value >= 32 && value < 127 ? (char)value : ' ';
            if (line[j] != ' ') count = j + 1u;
        }
        line[count] = 0;
        if (count) lib_c_printf("[VGA] %s\n", line);
    }
    lib_c_fflush(lib_c_stdout);
}
