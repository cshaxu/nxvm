#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/console/console_interface.h"
#include "lib/console/binding_interface.h"

_Static_assert(_Generic(((lib_console_text_frame *)0)->cursor_visible, lib_bool: 1, default: 0), "cursor visibility boolean");


typedef struct lib_console_test_probe {
    const lib_console_event *source;
    lib_console_event event;
    lib_u32 events;
    char output[32];
    lib_size output_length;
    lib_u32 frames;
    lib_status frame_status;
    lib_u32 columns;
} lib_console_test_probe;

static void lib_console_test_probe_event(void *context, const lib_console_event *event)
{
    lib_console_test_probe *probe = (lib_console_test_probe *)context;
    lib_test_assert(event == probe->source);
    probe->event = *event;
    ++probe->events;
}

static lib_status lib_console_test_probe_output(void *context,
    lib_console *source, lib_u32 generation, const char *text,
    lib_size length)
{
    lib_test_assert(source && generation);
    lib_console_test_probe *probe = (lib_console_test_probe *)context;
    if (length >= sizeof(probe->output)) return LIB_STATUS_LIMIT_EXCEEDED;
    lib_memory_copy(probe->output, text, length);
    probe->output[length] = '\0';
    probe->output_length = length;
    return LIB_STATUS_OK;
}

static lib_status lib_console_test_probe_frame(void *context,
    lib_console *source, lib_u32 generation, const lib_console_text_frame *frame)
{
    lib_test_assert(source && generation);
    lib_console_test_probe *probe = (lib_console_test_probe *)context;
    lib_test_assert(frame->columns == probe->columns && frame->stride == 80u && frame->rows == 25u);
    ++probe->frames;
    return probe->frame_status;
}

static void lib_console_test_check_projection(void)
{
    lib_console_cell tail;
    const lib_u32 scalars[] = { 0x4e2du, 0x10000u, 0x1f600u, 0x10ffffu };
    const lib_u16 leads[] = { 0x4e2du, 0xd800u, 0xd83du, 0xdbffu };
    const lib_u16 tails[] = { ' ', 0xdc00u, 0xde00u, 0xdfffu };
    for (lib_size i = 0; i < sizeof(scalars) / sizeof(scalars[0]); ++i) {
        lib_console_cell cell = lib_console_project_cell(scalars[i], 0x1eu, LIB_TRUE, &tail);
        lib_test_assert(cell.character == leads[i] && tail.character == tails[i]);
        lib_test_assert(cell.attribute == 0x1eu && tail.attribute == 0x1eu && cell.underline && tail.underline);
        cell = lib_console_project_cell(scalars[i], 0x2eu, LIB_FALSE, LIB_NULL);
        lib_test_assert(cell.character == (i ? 0xfffdu : 0x4e2du) && !cell.underline);
    }
}

int main(void)
{
    lib_console_test_check_projection();
    lib_console *console = LIB_NULL;
    lib_console_event event = { 0 };
    lib_console_test_probe probe = { .source = &event, .columns = 80u };
    lib_console_test_probe next = { .columns = 80u };
    lib_console_cell cells[2000] = {0};
    lib_console_text_frame frame = { .columns = 80u, .rows = 25u, .stride = 80u,
        .capacity = 2000u, .cells = cells };
    lib_console_output_binding binding = {
        lib_console_test_probe_output, lib_console_test_probe_frame, &probe, 1u
    };

    lib_test_assert(lib_console_create(&console) == LIB_STATUS_OK);
    lib_test_assert(console != LIB_NULL);
    lib_test_assert(lib_console_retain(console) == console);
    lib_console_release(console);
    lib_test_assert(lib_console_write_text(console, "x", 1u) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_write_text(console, LIB_NULL, 0u) == LIB_STATUS_OK);
    lib_console_set_event_sink(console, lib_console_test_probe_event, &probe);
    event.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    event.binding_generation = 7u;
    event.value.raw_key.virtual_key = 'P';
    event.value.raw_key.pressed = LIB_TRUE;
    lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_OK);
    lib_console_set_generation(console, 7u);
    lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_OK);
    lib_test_assert(probe.events == 1u);
    lib_test_assert(probe.event.binding_generation == 7u);
    lib_test_assert(probe.event.value.raw_key.virtual_key == 'P');
    event.binding_generation = 6u;
    lib_test_assert(probe.event.binding_generation == 7u);
    lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_OK);
    event.binding_generation = 0u;
    lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_OK);
    lib_console_set_generation(console, 0u);
    event.binding_generation = 7u;
    lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_OK);
    lib_console_set_generation(console, 8u);
    lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_OK);
    event.binding_generation = 8u;
    lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_OK);
    lib_test_assert(probe.events == 2u);
    lib_test_assert(LIB_CONSOLE_LINE_CAPACITY == 1024u);
    event.kind = (lib_console_event_kind)-1;
    lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_INVALID_ARGUMENT);
    for (lib_u32 i = 0; i < 2; ++i) {
        event.kind = i ? LIB_CONSOLE_EVENT_REJECTED_LINE : LIB_CONSOLE_EVENT_COOKED_LINE;
        event.value.line.length = 1023u;
        lib_memory_set(event.value.line.text, 'a', 1023u);
        event.value.line.text[1023] = '\0';
        lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_OK);
        lib_test_assert(probe.event.kind == event.kind && probe.event.value.line.length == 1023u);
        event.value.line.length = 1024u;
        lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_INVALID_ARGUMENT);
    }
    lib_test_assert(probe.events == 4u);
    lib_console_set_output_binding(console, &binding);
    lib_test_assert(lib_console_write_text(console, event.value.line.text, 1023u) ==
        LIB_STATUS_LIMIT_EXCEEDED);
    binding.context = &next; /* Console owns a copy, not this descriptor. */
    lib_test_assert(lib_console_write_text(console, "hello", 5u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text(console, "\xf0\x9f\x8e\xb5", 4u) == LIB_STATUS_OK);
    lib_test_assert(probe.output_length == 4u &&
        lib_memory_compare(probe.output,"\xf0\x9f\x8e\xb5",4u) == 0);
    lib_test_assert(lib_console_write_text(console, "\xf0\x9f\x8e\xb5", 3u) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_console_write_text(console, "\xed\xa0\x80", 3u) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_console_write_text(console, "", 0u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text(console, LIB_NULL, 0u) == LIB_STATUS_OK);
    lib_test_assert(probe.output_length == 4u);
    lib_test_assert(lib_console_write_text(console, "hello", 5u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(console, &frame) == LIB_STATUS_OK);
    lib_test_assert(probe.frames == 1u && next.frames == 0u);
    frame.columns = 81u;
    lib_test_assert(lib_console_write_text_frame(console, &frame) == LIB_STATUS_INVALID_ARGUMENT);
    frame.columns = 80u; frame.rows = 51u;
    lib_test_assert(lib_console_write_text_frame(console, &frame) == LIB_STATUS_INVALID_ARGUMENT);
    frame.rows = 0u;
    lib_test_assert(lib_console_write_text_frame(console, &frame) == LIB_STATUS_INVALID_ARGUMENT);
    frame.rows = 25u;
    frame.cells = LIB_NULL;
    lib_test_assert(lib_console_write_text_frame(console, &frame) == LIB_STATUS_INVALID_ARGUMENT);
    frame.cells = cells;
    lib_test_assert(probe.frames == 1u);
    lib_test_assert(probe.output_length == 5u);
    lib_test_assert(lib_text_compare(probe.output, "hello") == 0);
    lib_console_set_output_binding(console, &binding);
    lib_test_assert(lib_console_write_text(console, "next", 4u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(console, &frame) == LIB_STATUS_OK);
    lib_test_assert(next.frames == 1u && lib_text_compare(next.output, "next") == 0);
    lib_test_assert(probe.frames == 1u && lib_text_compare(probe.output, "hello") == 0);
    lib_console_set_output_binding(console, LIB_NULL);
    lib_test_assert(lib_console_write_text(console, "x", 1u) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_write_text_frame(console, &frame) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(next.frames == 1u && next.output_length == 4u);
    binding.text = LIB_NULL;
    lib_console_set_output_binding(console, &binding);
    lib_test_assert(lib_console_write_text(console, "x", 1u) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_write_text_frame(console, &frame) == LIB_STATUS_OK);
    lib_test_assert(next.frames == 2u && next.output_length == 4u);
    next.columns = frame.columns = 79u;
    cells[79].character = 0xd800u; /* Padding, outside the visible columns. */
    next.frame_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(lib_console_write_text_frame(console, &frame) == LIB_STATUS_IO_ERROR);
    next.frame_status = LIB_STATUS_OK;
    lib_test_assert(lib_console_write_text_frame(console, &frame) == LIB_STATUS_OK);
    binding.text = lib_console_test_probe_output;
    binding.frame = LIB_NULL;
    lib_console_set_output_binding(console, &binding);
    lib_test_assert(lib_console_write_text(console, "x", 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(console, &frame) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(next.frames == 4u && next.output_length == 1u);
    lib_console_set_event_sink(console, LIB_NULL, LIB_NULL);
    lib_test_assert(lib_console_deliver_event(console, &probe.event) == LIB_STATUS_INVALID_STATE);
    lib_console_release(console);
    return 0;
}
