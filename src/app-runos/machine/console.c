#include "lib/types/atomic_interface.h"
#include "driver_interface.h"
#include "../firmware/firmware_interface.h"
#include "lib/types/file_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "x86-nxvm/machine/frame_interface.h"

/* SeaVGABIOS mode 3 drives nine dots per cell, including the line graphics
 * extension. Publish the actual 720x400 indexed raster through normal VGA
 * frame conversion. Console continues to consume the original cells. */
static void mode3_pixels(x86_video_snapshot *screen)
{
    const lib_u8 *font = runos_vga_font16();
    screen->kind = X86_VIDEO_KIND_TEXT_PIXELS;
    screen->pixel_width = screen->columns * 9u;
    screen->pixel_height = screen->rows * 16u;
    lib_u8 *dot = screen->pixels;
    for (lib_u32 y = 0; y < screen->pixel_height; ++y) {
        const lib_u32 scan = y % 16u;
        const lib_u32 row = y / 16u;
        const lib_bool cursor = screen->cursor_visible && row == screen->cursor_y &&
            scan >= screen->cursor_top && scan <= screen->cursor_bottom;
        for (lib_u32 x = 0; x < screen->columns; ++x) {
            const lib_u32 cell = row * X86_VIDEO_MAX_COLUMNS + x;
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

static lib_bool indexed_current(runos_engine *engine, lib_bool window)
{
    x86_video_snapshot_observation observation;
    return engine->indexed_window == window &&
        x86_nxvm_board_observe_display_snapshot(engine->board, LIB_TRUE,
            engine->indexed_generation, &observation) == LIB_STATUS_OK &&
        !observation.capture_required &&
        runos_frame_current(emulator_machine_frame_exchange(engine->host), engine->indexed_frame);
}

static void remember_indexed(runos_engine *engine, const kvm_window_frame_storage *writer,
    lib_bool view)
{
    x86_video_snapshot_observation observation;
    if (x86_nxvm_board_observe_display_snapshot(engine->board, LIB_FALSE, 0u,
            &observation) != LIB_STATUS_OK || !observation.generation_reliable) return;
    engine->indexed_frame = writer;
    engine->indexed_generation = observation.generation;
    engine->indexed_window = view;
}

static lib_status frame_error(runos_engine *engine, const char *stage, lib_status status)
{
    (void)lib_c_snprintf(engine->failure, sizeof(engine->failure),
        "%s status %d mode %08X pitch %u origin %u after linear %d",
        stage, status, engine->display.chip.mode, engine->display.chip.pitch,
        engine->display.chip.origin, engine->linear_presented);
    return status;
}

/* The executor owns the snapshot. Native presentation includes cursor changes. */
lib_status runos_capture(void *context, kvm_window_frame_storage *window,
    kvm_console_text_frame *console, lib_bool *produced)
{
    static x86_video_snapshot snapshot;
    runos_engine *engine = context;
    *produced = LIB_FALSE;
    const lib_bool retrace = engine->clock.target_ticks >= engine->clock.next_video;
    if (!runos_frame_due(&engine->clock, engine->display.chip.period)) return LIB_STATUS_OK;
    if (retrace) runos_display_retrace(&engine->display);
    runos_raster raster;
    if (engine->host && runos_display_raster(&engine->display, &raster)) {
        engine->clock.vga_retry = 0;
        engine->indexed_frame = LIB_NULL;
        if (raster.palette) {
            const lib_status copy = x86_nxvm_board_copy_vga_palette(engine->board,
                engine->display.chip.palette);
            if (copy != LIB_STATUS_OK) return frame_error(engine, "palette", copy);
        }
        lib_status status = runos_scanout(emulator_machine_frame_exchange(engine->host),
            window, &raster, produced);
        if (status != LIB_STATUS_OK) return frame_error(engine, "scanout", status);
        engine->linear_presented = LIB_TRUE;
        return status;
    }
    /* NT5 briefly restores VGA text between graphics modes. Keep the
     * adaptive window (and its placement) alive across that handoff. */
    const lib_bool view = lib_atomic_i32_load_explicit(&engine->window, LIB_MEMORY_ORDER_ACQUIRE) ||
        engine->display.chip.armed;
    const lib_bool refresh = engine->indexed_frame != LIB_NULL;
    if (refresh && indexed_current(engine, view)) return LIB_STATUS_OK;
    engine->indexed_frame = LIB_NULL;
    lib_status status = x86_nxvm_board_capture_display_snapshot(engine->board, &snapshot);
    if (runos_vga_transition(&engine->clock, status)) return LIB_STATUS_OK;
    if (status != LIB_STATUS_OK) return frame_error(engine, "VGA snapshot", status);
    const lib_bool pixels = engine->host && snapshot.kind == X86_VIDEO_KIND_TEXT &&
        snapshot.columns == 80u && snapshot.rows == 25u && view;
    if (!refresh && !engine->linear_presented && pixels == engine->window_presented && !snapshot.buffer_changed && !(engine->host && snapshot.cursor_changed))
        return LIB_STATUS_OK;
    if (!engine->host && snapshot.kind != X86_VIDEO_KIND_TEXT) return LIB_STATUS_OK;
    if (pixels) mode3_pixels(&snapshot);
    status = x86_nxvm_machine_frame_from_display(&snapshot, 0u, window, console);
    if (status == LIB_STATUS_OK) {
        if (engine->host && (snapshot.kind == X86_VIDEO_KIND_VGA_PLANAR16 ||
                snapshot.kind == X86_VIDEO_KIND_VGA_320X200X256))
            remember_indexed(engine, window, view);
        engine->window_presented = pixels;
        engine->linear_presented = LIB_FALSE;
    }
    else return frame_error(engine, "VGA frame", status);
    *produced = LIB_TRUE;
    return LIB_STATUS_OK;
}

void runos_print_frame(void *context, const kvm_window_frame *frame)
{
    (void)context;
    if (!frame->text) return; /* The pipe reports text, never graphics. */
    const kvm_text_frame *text = &frame->text->base;
    for (lib_u32 i = 0; i < text->text_rows; ++i) {
        char line[X86_VIDEO_MAX_COLUMNS + 1u];
        lib_u32 count = 0;
        for (lib_u32 j = 0; j < text->text_columns; ++j) {
            const lib_u8 value = text->cells[i * text->stride + j].glyph_index;
            line[j] = value >= 32 && value < 127 ? (char)value : ' ';
            if (line[j] != ' ') count = j + 1u;
        }
        line[count] = 0;
        if (count) lib_c_printf("[VGA] %s\n", line);
    }
    lib_c_fflush(lib_c_stdout);
}
