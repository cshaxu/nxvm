#include "driver_interface.h"
#include "lib/types/file_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/adapter/frame_interface.h"

static lib_bool dll_runos_machine_indexed_current(dll_runos_machine_engine *engine)
{
    ibmpc_hardware_chips_video_snapshot_observation observation;
    return ibmpc_hardware_board_base_observe_display_snapshot(engine->board, LIB_TRUE,
            engine->indexed_generation, &observation) == LIB_STATUS_OK &&
        !observation.capture_required;
}

static void dll_runos_machine_remember_indexed(dll_runos_machine_engine *engine)
{
    ibmpc_hardware_chips_video_snapshot_observation observation;
    if (ibmpc_hardware_board_base_observe_display_snapshot(engine->board, LIB_FALSE, 0u,
            &observation) != LIB_STATUS_OK || !observation.generation_reliable) return;
    engine->indexed_frame = LIB_TRUE;
    engine->indexed_generation = observation.generation;
}

static lib_status dll_runos_machine_frame_error(dll_runos_machine_engine *engine, const char *stage, lib_status status)
{
    (void)lib_c_snprintf(engine->failure, sizeof(engine->failure),
        "%s status %d mode %08X pitch %u origin %u after linear %d",
        stage, status, ibmpc_hardware_chips_svga_read(&engine->display.chip, 0), ibmpc_hardware_chips_svga_read(&engine->display.chip, 4),
        dll_runos_board_display_origin(&engine->display), engine->linear_presented);
    return status;
}

/* Between VP runs, query only the pages covering visible
 * rows, including any gaps. Host writes invalidate sampled separately. */
static lib_bool dll_runos_machine_clean_primary(dll_runos_machine_engine *engine,
    const ibmpc_hardware_chips_svga_raster *view)
{
    const dll_runos_board_display *display = &engine->display;
    const lib_u32 offset = (lib_u32)((const lib_u8 *)view->pixels - (const lib_u8 *)display->chip.pixels);
    const lib_u32 start = offset & ~4095u;
    const lib_u32 end = offset + ((view->height - 1u) * view->stride + view->width) * 4u;
    return x86_core_base_machine_take_clean(engine->core, display->pci.bars[0].base + start,
        lib_pointer_to_uptr((const lib_u8 *)display->chip.pixels + start), ((end + 4095u) & ~4095u) - start);
}

/* The executor owns the snapshot. Native presentation includes cursor changes. */
lib_status dll_runos_machine_capture(void *context, kvm_types_window_frame_storage *window,
    lib_bool *produced)
{
    static ibmpc_hardware_chips_video_snapshot snapshot;
    dll_runos_machine_engine *engine = context;
    *produced = LIB_FALSE;
    const lib_bool retrace = engine->clock.target_ticks >= engine->clock.next_video;
    const lib_bool due = dll_runos_machine_frame_due(&engine->clock, engine->display.chip.period);
    engine->display.until_retrace_ns = (lib_u32)(engine->clock.next_video - engine->clock.target_ticks);
    if (!due) return LIB_STATUS_OK;
    if (retrace && dll_runos_board_display_retrace(&engine->display)) engine->halted = LIB_FALSE;
    ibmpc_hardware_chips_svga_raster raster;
    if (engine->host && dll_runos_board_display_raster(&engine->display, &raster)) {
        engine->clock.vga_retry = 0;
        engine->indexed_frame = LIB_FALSE;
        if (raster.palette) {
            const lib_status copy = ibmpc_hardware_board_base_copy_vga_palette(engine->board,
                engine->display.palette);
            if (copy != LIB_STATUS_OK) return dll_runos_machine_frame_error(engine, "palette", copy);
        }
        const lib_u32 *ramp = dll_runos_board_display_gamma(&engine->display);
        dll_runos_board_control *control = &engine->display.control;
        const lib_bool track = control->active && !engine->display.chip.bank && raster.format == 32u && !ramp;
        if (track && control->sampled && dll_runos_machine_clean_primary(engine, &raster)) return LIB_STATUS_OK;
        lib_status status = dll_runos_machine_scanout(&engine->history, window, &raster, ramp, produced);
        control->sampled = track && status == LIB_STATUS_OK;
        if (status != LIB_STATUS_OK) return dll_runos_machine_frame_error(engine, "scanout", status);
        engine->linear_presented = LIB_TRUE;
        return status;
    }
    engine->display.control.sampled = LIB_FALSE;
    /* Retain the last frame during a RunVBE resize or a hidden WDDM
     * source. The enhanced driver releases BAR3 before returning to VGA. */
    if (engine->linear_presented && (engine->display.resizing || engine->display.control.active))
        return LIB_STATUS_OK;
    const lib_bool refresh = engine->indexed_frame;
    if (refresh && dll_runos_machine_indexed_current(engine)) return LIB_STATUS_OK;
    engine->indexed_frame = LIB_FALSE;
    lib_status status = ibmpc_hardware_board_base_capture_display_snapshot(engine->board, &snapshot);
    if (dll_runos_machine_vga_transition(&engine->clock, status)) return LIB_STATUS_OK;
    if (status != LIB_STATUS_OK) return dll_runos_machine_frame_error(engine, "VGA snapshot", status);
    if (!refresh && !engine->linear_presented && !snapshot.buffer_changed && !(engine->host && snapshot.cursor_changed))
        return LIB_STATUS_OK;
    if (!engine->host && snapshot.kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT) return LIB_STATUS_OK;
    status = ibmpc_hardware_adapter_frame_from_display(&snapshot, 0u, window);
    if (status != LIB_STATUS_OK) return dll_runos_machine_frame_error(engine, "VGA frame", status);
    if (engine->host && (snapshot.kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_PLANAR16 ||
                snapshot.kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_VGA_320X200X256))
        dll_runos_machine_remember_indexed(engine);
    if (engine->linear_presented) kvm_base_window_frame_release(&engine->history.previous);
    engine->linear_presented = LIB_FALSE;
    *produced = LIB_TRUE;
    return LIB_STATUS_OK;
}

void dll_runos_machine_print_frame(void *context, const kvm_types_window_frame *frame)
{
    (void)context;
    if (!frame->text) return; /* The pipe reports text, never graphics. */
    const kvm_types_text_frame *text = frame->text;
    for (lib_u32 i = 0; i < text->text_rows; ++i) {
        char line[IBMPC_HARDWARE_CHIPS_VIDEO_MAX_COLUMNS + 1u];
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
