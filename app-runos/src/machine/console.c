#include "driver.h"
#include "lib/types/file.h"
#include "x86-nxvm/board-base/machine_board_interface.h"
#include "x86-nxvm/machine/frame_interface.h"

/* One console instance. The snapshot belongs to the executor, no guest
 * references escape into a published frame. Ignore cursor-only changes. */
lib_status runos_capture(void *context, kvm_window_frame_storage *window,
    kvm_console_text_frame *console, lib_bool *produced)
{
    static x86_video_snapshot snapshot;
    runos_engine *engine = context;
    *produced = LIB_FALSE;
    if (engine->clock.target_ticks < engine->clock.next_video) return LIB_STATUS_OK;
    engine->clock.next_video = engine->clock.target_ticks + 100000000u;
    lib_status status = x86_nxvm_board_capture_display_snapshot(engine->board, &snapshot);
    if (status != LIB_STATUS_OK) return status;
    if (snapshot.kind != X86_VIDEO_KIND_TEXT || !snapshot.buffer_changed)
        return LIB_STATUS_OK;
    status = x86_nxvm_machine_frame_from_display(&snapshot, 0u, window, console);
    *produced = status == LIB_STATUS_OK;
    return status;
}

void runos_print_frame(void *context, const kvm_window_frame *frame)
{
    (void)context;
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
