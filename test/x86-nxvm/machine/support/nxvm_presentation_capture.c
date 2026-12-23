#include "emulator_machine_fixture_interface.h"
#include "lib/types/memory_interface.h"
#include "nxvm_presentation_capture_interface.h"
#include "x86-nxvm/machine/machine_private.h"
#include "x86-nxvm/machine/display.h"

static kvm_window_frame_storage frame;

static lib_status capture(const x86_nxvm_machine *machine)
{
    static kvm_console_text_frame console;


    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (machine->executor != LIB_NULL) {
        /* The test reader cannot enter the bound executor's display driver. */
        if (!kvm_publisher_copy_published_frame(&vm_test_publisher,
                emulator_machine_run_generation(machine->executor), &frame))
            return LIB_STATUS_INVALID_STATE;
    } else if (x86_nxvm_machine_publish_display((x86_nxvm_machine *)machine, LIB_FALSE) !=
            LIB_STATUS_OK ||
        x86_nxvm_machine_frame_from_display(&machine->latest_snapshot,
            machine->display_generation, &frame, &console) != LIB_STATUS_OK)
        return LIB_STATUS_INVALID_STATE;
    return LIB_STATUS_OK;
}

lib_status test_nxvm_machine_capture_dos_text(const x86_nxvm_machine *machine,
    x86_nxvm_test_dos_text *text)
{
    const lib_status status = capture(machine);
    if (status != LIB_STATUS_OK) return status;
    if (frame.frame.graphics) return LIB_STATUS_INVALID_STATE;
    lib_size count = frame.data.text->base.capacity;
    if (count > sizeof(text->characters)) count = sizeof(text->characters);
    for (lib_size i = 0u; i < count; ++i)
        text->characters[i] = (lib_u8)frame.data.text->base.cells[i].glyph_index;
    if (count < sizeof(text->characters))
        lib_memory_set(text->characters + count, 0, sizeof(text->characters) - count);
    return LIB_STATUS_OK;
}

lib_status test_nxvm_machine_capture_presentation(const x86_nxvm_machine *machine,
    x86_nxvm_test_guest_display_frame *out_frame)
{
    lib_size cell;
    if (out_frame == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    const lib_status status = capture(machine);
    if (status != LIB_STATUS_OK) return status;
    lib_memory_set(out_frame, 0, sizeof(*out_frame));
    out_frame->generation = frame.frame.sequence;
    if (frame.frame.graphics)
        return test_nxvm_machine_capture_graphics(frame.data.graphics,
            machine->executor == LIB_NULL ? &machine->latest_snapshot : LIB_NULL, out_frame);
    out_frame->kind = X86_NXVM_TEST_GUEST_DISPLAY_KIND_TEXT;
    out_frame->columns = (lib_u16)frame.data.text->base.text_columns;
    out_frame->rows = (lib_u16)frame.data.text->base.text_rows;
    out_frame->text_cell_height = (lib_u8)frame.data.text->base.font_height;
    out_frame->cursor_top = frame.data.text->base.cursor[0].start;
    out_frame->cursor_bottom = frame.data.text->base.cursor[0].height == 0u ? 0u :
        frame.data.text->base.cursor[0].start + frame.data.text->base.cursor[0].height - 1u;
    out_frame->cursor_x = (lib_u16)frame.data.text->base.cursor_column;
    out_frame->cursor_y = (lib_u16)frame.data.text->base.cursor_row;
    out_frame->cursor_visible = frame.data.text->base.cursor_mode != KVM_CURSOR_DISABLED &&
        frame.data.text->base.cursor_phase;
    out_frame->text_glyphs_present = LIB_TRUE;
    for (cell = 0u; cell < frame.data.text->base.capacity &&
            cell < X86_NXVM_TEST_GUEST_DISPLAY_MAX_CELLS; ++cell) {
        out_frame->characters[cell] = (lib_u8)frame.data.text->base.cells[cell].glyph_index;
        out_frame->attributes[cell] = (lib_u8)(
            frame.data.text->base.cells[cell].foreground |
            (frame.data.text->base.cells[cell].background << 4u));
    }
    lib_memory_copy(out_frame->text_glyphs, frame.data.text->font,
        sizeof(out_frame->text_glyphs));
    lib_memory_copy(out_frame->palette_rgb, frame.data.text->base.text_palette,
        sizeof(out_frame->palette_rgb));
    return LIB_STATUS_OK;
}
