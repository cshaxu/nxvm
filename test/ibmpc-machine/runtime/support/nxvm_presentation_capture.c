#include "kvm/base/frame_interface.h"
#include "emulator_machine_fixture_interface.h"
#include "lib/types/memory_interface.h"
#include "nxvm_presentation_capture_interface.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "ibmpc-machine/runtime/display.h"

static kvm_types_window_frame_storage ibmpc_machine_test_runtime_support_frame;

static lib_status ibmpc_machine_test_runtime_support_capture(const ibmpc_machine_runtime_instance *machine)
{
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (machine->executor != LIB_NULL) {
        /* The test reader cannot enter the bound executor's display driver. */
        if (!kvm_base_publisher_copy_published_frame(&ibmpc_machine_test_runtime_support_publisher,
                emulator_machine_run_generation(machine->executor), &ibmpc_machine_test_runtime_support_frame))
            return LIB_STATUS_INVALID_STATE;
    } else if (ibmpc_machine_runtime_publish_display((ibmpc_machine_runtime_instance *)machine, LIB_FALSE) !=
            LIB_STATUS_OK ||
        ibmpc_hardware_adapter_frame_from_display(&machine->latest_snapshot,
            machine->display_generation, &ibmpc_machine_test_runtime_support_frame) != LIB_STATUS_OK)
        return LIB_STATUS_INVALID_STATE;
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_test_runtime_support_machine_capture_dos_text(const ibmpc_machine_runtime_instance *machine,
    ibmpc_machine_test_runtime_support_dos_text *text)
{
    const lib_status status = ibmpc_machine_test_runtime_support_capture(machine);
    if (status != LIB_STATUS_OK) return status;
    if (ibmpc_machine_test_runtime_support_frame.frame.graphics) return LIB_STATUS_INVALID_STATE;
    lib_size count = ibmpc_machine_test_runtime_support_frame.data.text->capacity;
    if (count > sizeof(text->characters)) count = sizeof(text->characters);
    for (lib_size i = 0u; i < count; ++i)
        text->characters[i] = (lib_u8)kvm_base_text_symbol(ibmpc_machine_test_runtime_support_frame.data.text->cells[i]);
    if (count < sizeof(text->characters))
        lib_memory_set(text->characters + count, 0, sizeof(text->characters) - count);
    return LIB_STATUS_OK;
}

lib_status ibmpc_machine_test_runtime_support_machine_capture_presentation(const ibmpc_machine_runtime_instance *machine,
    ibmpc_hardware_test_adapter_guest_display_frame *out_frame)
{
    lib_size cell;
    if (out_frame == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    const lib_status status = ibmpc_machine_test_runtime_support_capture(machine);
    if (status != LIB_STATUS_OK) return status;
    lib_memory_set(out_frame, 0, sizeof(*out_frame));
    out_frame->generation = ibmpc_machine_test_runtime_support_frame.frame.sequence;
    if (ibmpc_machine_test_runtime_support_frame.frame.graphics)
        return ibmpc_hardware_test_adapter_capture_graphics(ibmpc_machine_test_runtime_support_frame.data.graphics,
            machine->executor == LIB_NULL ? &machine->latest_snapshot : LIB_NULL, out_frame);
    out_frame->kind = IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_KIND_TEXT;
    out_frame->columns = (lib_u16)ibmpc_machine_test_runtime_support_frame.data.text->text_columns;
    out_frame->rows = (lib_u16)ibmpc_machine_test_runtime_support_frame.data.text->text_rows;
    out_frame->text_cell_height = (lib_u8)ibmpc_machine_test_runtime_support_frame.data.text->font_height;
    out_frame->cursor_top = ibmpc_machine_test_runtime_support_frame.data.text->cursor[0].start;
    out_frame->cursor_bottom = ibmpc_machine_test_runtime_support_frame.data.text->cursor[0].height == 0u ? 0u :
        ibmpc_machine_test_runtime_support_frame.data.text->cursor[0].start + ibmpc_machine_test_runtime_support_frame.data.text->cursor[0].height - 1u;
    out_frame->cursor_x = (lib_u16)ibmpc_machine_test_runtime_support_frame.data.text->cursor_column;
    out_frame->cursor_y = (lib_u16)ibmpc_machine_test_runtime_support_frame.data.text->cursor_row;
    out_frame->cursor_visible = ibmpc_machine_test_runtime_support_frame.data.text->cursor_mode != KVM_TYPES_CURSOR_DISABLED &&
        ibmpc_machine_test_runtime_support_frame.data.text->cursor_phase;
    out_frame->text_glyphs_present = LIB_TRUE;
    for (cell = 0u; cell < ibmpc_machine_test_runtime_support_frame.data.text->capacity &&
            cell < IBMPC_HARDWARE_TEST_ADAPTER_GUEST_DISPLAY_MAX_CELLS; ++cell) {
        out_frame->characters[cell] = (lib_u8)kvm_base_text_symbol(ibmpc_machine_test_runtime_support_frame.data.text->cells[cell]);
        out_frame->attributes[cell] = (lib_u8)kvm_base_text_attribute(ibmpc_machine_test_runtime_support_frame.data.text->cells[cell]);
    }
    lib_memory_copy(out_frame->text_glyphs, ibmpc_machine_test_runtime_support_frame.data.text->font->primary,
        sizeof(out_frame->text_glyphs));
    lib_memory_copy(out_frame->palette_rgb, ibmpc_machine_test_runtime_support_frame.data.text->text_palette,
        sizeof(out_frame->palette_rgb));
    return LIB_STATUS_OK;
}
