#include "lib/types/process_interface.h"
#include "lib/types/memory_interface.h"
#include "kvm/console/console.h"
#include "lib/types/atomic_interface.h"

static lib_bool kvm_console_emit_normalized(void *context, const kvm_input_event *event)
{
    kvm_console *console = context;
    return kvm_component_emit(&console->base, event);
}

void kvm_console_receive_event(void *context,
    const lib_console_event *event)
{
    kvm_console *console = (kvm_console *)context;
    kvm_input_event input = { 0 };

    if (console == LIB_NULL || event == LIB_NULL ||
        lib_atomic_i32_load_explicit(&console->base.stopping,
            LIB_MEMORY_ORDER_ACQUIRE) != 0)
        return;
    if (event->kind == LIB_CONSOLE_EVENT_INPUT_RESET) {
        if (console->previous_mouse_valid) {
            input.type = KVM_EVENT_MOUSE;
            input.data.mouse.relative = LIB_TRUE;
            (void)kvm_console_emit_normalized(console, &input);
        }
        if (!kvm_component_reset_input(&console->base)) return;
        console->previous_mouse_valid = LIB_FALSE;
    } else if (event->kind == LIB_CONSOLE_EVENT_ACTIVATED ||
            event->kind == LIB_CONSOLE_EVENT_REDRAW) {
        kvm_component_mailboxes_redraw_frame(&console->base.mailboxes);
        lib_status status = kvm_component_mailboxes_notify(&console->base.mailboxes);
        if (status != LIB_STATUS_OK) kvm_component_fail(&console->base, status);
    } else if (event->kind == LIB_CONSOLE_EVENT_IO_FAILURE) {
        kvm_component_fail(&console->base, LIB_STATUS_IO_ERROR);
    } else if (event->kind == LIB_CONSOLE_EVENT_RAW_KEY) {
        (void)kvm_keyboard_submit_input(&console->base.hotkey_matcher, &event->value.raw_key,
            kvm_console_emit_normalized, console);
    } else if (event->kind == LIB_CONSOLE_EVENT_RAW_MOUSE) {
        const lib_console_raw_mouse *mouse = &event->value.raw_mouse;

        input.type = KVM_EVENT_MOUSE;
        input.data.mouse.relative = LIB_TRUE;
        if (console->previous_mouse_valid) {
            input.data.mouse.delta_x = (mouse->column - console->previous_mouse_x) * 8;
            input.data.mouse.delta_y = (mouse->row - console->previous_mouse_y) * 16;
        }
        console->previous_mouse_x = mouse->column;
        console->previous_mouse_y = mouse->row;
        console->previous_mouse_valid = LIB_TRUE;
        input.data.mouse.absolute_x = mouse->column;
        input.data.mouse.absolute_y = mouse->row;
        input.data.mouse.cell_valid = LIB_TRUE;
        input.data.mouse.wheel_x = mouse->wheel_x;
        input.data.mouse.wheel_y = mouse->wheel_y;
        input.data.mouse.buttons = mouse->buttons;
        input.data.mouse.double_click = mouse->double_click;
        (void)kvm_console_emit_normalized(console, &input);
    }
}

static lib_bool kvm_console_has_underline(const kvm_text_frame *text)
{
    lib_u32 height = text->font_height ? text->font_height : KVM_TEXT_FONT_DEFAULT_HEIGHT;
    return text->underline_row < height;
}

static lib_console_cell kvm_console_project(const kvm_text_font *font, kvm_text_cell cell,
    lib_bool has_underline, lib_console_cell *tail)
{
    lib_u32 symbol = kvm_text_symbol(cell);
    lib_u32 attribute = kvm_text_attribute(cell);
    if (symbol >= KVM_TEXT_GLYPH_BASE) {
        lib_u32 glyph = symbol - KVM_TEXT_GLYPH_BASE;
        symbol = (glyph < 256u ? font->characters.primary : font->characters.secondary)[glyph & 255u];
    } else if (kvm_text_width(cell) == KVM_TEXT_TAIL) {
        return *tail;
    }
    return lib_console_project_cell(symbol, (lib_u8)attribute, has_underline && (attribute & 0x100u),
        kvm_text_width(cell) == KVM_TEXT_WIDE ? tail : LIB_NULL);
}

lib_status kvm_console_publish_text_frame(kvm_console *console,
    const kvm_text_frame *text, const kvm_text_frame *previous)
{
    lib_console_text_frame text_frame = { 0 };
    kvm_text_cursor_span spans[2];
    lib_bool has_underline = kvm_console_has_underline(text);
    lib_size count = (lib_size)text->text_columns * text->text_rows;

    if (count != console->mapped_count) {
        lib_console_cell *mapped = lib_allocate(count * sizeof(*mapped));
        if (mapped == LIB_NULL) return LIB_STATUS_NO_MEMORY;
        lib_release(console->mapped_cells);
        console->mapped_cells = mapped;
        console->mapped_count = count;
        previous = LIB_NULL;
    }
    text_frame.cells = console->mapped_cells;
    text_frame.stride = text->text_columns;
    text_frame.capacity = count;
    text_frame.columns = text->text_columns;
    text_frame.rows = text->text_rows;
    text_frame.cells_unchanged = previous != LIB_NULL &&
        previous->text_columns == text->text_columns &&
        previous->text_rows == text->text_rows;
    for (lib_size row = 0u; row < text->text_rows; ++row) {
        lib_console_cell tail = { 0 };
        for (lib_size column = 0u; column < text->text_columns; ++column) {
            lib_size index = row * text_frame.stride + column;
            lib_console_cell mapped = kvm_console_project(text->font,
                text->cells[row * text->stride + column], has_underline, &tail);
            if (text_frame.cells_unchanged)
                text_frame.cells_unchanged = lib_memory_compare(&text_frame.cells[index],
                    &mapped, sizeof(mapped)) == 0;
            text_frame.cells[index] = mapped;
        }
    }
    lib_memory_copy(text_frame.palette, text->text_palette, sizeof(text_frame.palette));
    text_frame.cursor_column = text->cursor_column;
    text_frame.cursor_row = text->cursor_row;
    /* Native Console owns blinking; source phase cannot be reproduced exactly. */
    text_frame.cursor_visible = kvm_text_cursor_shape(text,
        &text_frame.font_height, spans) != 0u;
    text_frame.cursor_phase = LIB_TRUE;
    /* The native cursor uses the first span and an inverted full-cell range. */
    if (text_frame.cursor_visible) {
        lib_u32 top = spans[0].start;
        lib_u32 bottom = top + spans[0].height;
        if (top == 0u && bottom == text_frame.font_height)
            text_frame.cursor_top = 1u;
        else {
            text_frame.cursor_top = (lib_u8)top;
            text_frame.cursor_bottom = (lib_u8)(bottom - 1u);
        }
    }
    return lib_console_write_text_frame(console->logical_console, &text_frame);
}

static void kvm_console_consume_frame(kvm_console *console, lib_status *latest)
{
    const void *previous;
    const kvm_text_frame *frame =
        kvm_component_mailboxes_take_frame(&console->base.mailboxes, &previous);
    if (frame == LIB_NULL) return;

    *latest = kvm_console_publish_text_frame(console, frame, previous);
    /* Retain a skipped frame for redraw when this Console becomes current. */
    lib_bool retained = *latest == LIB_STATUS_OK || *latest == LIB_STATUS_INVALID_STATE;
    kvm_component_mailboxes_finish_frame(&console->base.mailboxes, retained);
    if (!retained) kvm_component_fail(&console->base, *latest);
}

void kvm_console_run(kvm_console *console)
{
    lib_status latest = LIB_STATUS_OK;
    base_sync_event *events[] = { console->base.mailboxes.wake, console->stop };
    while (lib_atomic_i32_load_explicit(&console->base.stopping,
        LIB_MEMORY_ORDER_ACQUIRE) == 0) {
        kvm_component_control control;
        lib_u32 event_index;
        base_sync_wait_result wake;

        wake = base_sync_wait_any(events, 2u, LIB_NULL, LIB_UINT32_MAX,
            &event_index);
        if (wake != BASE_SYNC_WAIT_SIGNALED) {
            kvm_component_fail(&console->base, LIB_STATUS_IO_ERROR);
            break;
        }
        while (kvm_component_take_control(&console->base, &control)) {
            if (control.kind != KVM_COMPONENT_CONTROL_REQUEST_ACK) {
                kvm_component_fail(&console->base, LIB_STATUS_INVALID_ARGUMENT);
                goto done;
            }
            kvm_console_consume_frame(console, &latest);
            kvm_component_acknowledge(&console->base, latest);
        }
        if (!lib_atomic_i32_load_explicit(&console->base.stopping, LIB_MEMORY_ORDER_ACQUIRE))
            kvm_console_consume_frame(console, &latest);
    }
done:
    /* Detach waits for any in-flight callback on every exit, including a
     * failed wake. Retirement is the final input fact from this source. */
    lib_atomic_i32_store_explicit(&console->base.stopping, 1, LIB_MEMORY_ORDER_RELEASE);
    lib_console_set_event_sink(console->logical_console, LIB_NULL, LIB_NULL);
    kvm_component_retire(&console->base, LIB_STATUS_OK);
}

lib_status kvm_console_worker_start(kvm_console *console)
{
    lib_status status = base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &console->stop);
    if (status != LIB_STATUS_OK) return LIB_STATUS_NO_MEMORY;
    /* Install before launch so even immediate worker failure detaches last. */
    lib_console_set_event_sink(console->logical_console, kvm_console_receive_event, console);
    status = kvm_console_platform_start(console);
    if (status != LIB_STATUS_OK) {
        lib_console_set_event_sink(console->logical_console, LIB_NULL, LIB_NULL);
        base_sync_event_destroy(console->stop);
    }
    return status;
}

lib_status kvm_console_worker_join(kvm_console *console)
{
    /* Destruction closes admission. A separate terminal wake covers failed notification.
     * If the wake fails only an already finished worker may be reclaimed. */
    lib_status status = base_sync_event_signal(console->stop);
    lib_status joined = kvm_console_platform_join(console, status == LIB_STATUS_OK);
    if (joined == LIB_STATUS_INTERNAL_ERROR)
        lib_process_exit_immediate(LIB_STATUS_INTERNAL_ERROR);
    base_sync_event_destroy(console->stop);
    return status == LIB_STATUS_OK ? joined : status;
}
