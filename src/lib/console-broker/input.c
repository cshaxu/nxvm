#include "lib/console/binding_interface.h"
#include "lib/console-broker/console_backend.h"

lib_bool console_broker_append_line(console_broker_line *line,
    const lib_u16 *units, lib_u32 count)
{
    for (lib_u32 i = 0u; i < count; ++i) {
        if (units[i] == '\n') return LIB_TRUE;
        if (units[i] == '\r') continue;
        if (!units[i] || line->count == LIB_CONSOLE_LINE_CAPACITY - 1u)
            line->rejected = LIB_TRUE;
        else line->units[line->count++] = units[i];
    }
    return LIB_FALSE;
}

lib_status console_broker_finish_line(lib_console *console, lib_u32 generation,
    lib_console_event *event, lib_bool rejected)
{
    event->kind = rejected ? LIB_CONSOLE_EVENT_REJECTED_LINE : LIB_CONSOLE_EVENT_COOKED_LINE;
    event->binding_generation = generation;
    event->value.line.text[event->value.line.length] = '\0';
    return lib_console_deliver_event(console, event);
}

lib_status console_broker_key(lib_console *console, lib_u32 generation,
    const lib_key_record *key)
{
    lib_console_event event;
    event.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    event.binding_generation = generation;
    event.value.raw_key = *key;
    return lib_console_deliver_event(console, &event);
}

lib_status console_broker_mouse(lib_console *console, lib_u32 generation,
    lib_console_raw_mouse mouse)
{
    lib_console_event event;
    event.kind = LIB_CONSOLE_EVENT_RAW_MOUSE;
    event.binding_generation = generation;
    event.value.raw_mouse = mouse;
    return lib_console_deliver_event(console, &event);
}

lib_status console_broker_control(lib_console *console, lib_u32 generation,
    lib_console_event_kind kind)
{
    lib_console_event event;
    event.kind = kind;
    event.binding_generation = generation;
    return lib_console_deliver_event(console, &event);
}

lib_status console_broker_reset(lib_console *console, lib_u32 generation)
{
    return console_broker_control(console, generation, LIB_CONSOLE_EVENT_INPUT_RESET);
}

void console_broker_redraw(lib_console *console, lib_u32 generation)
{
    (void)console_broker_control(console, generation, LIB_CONSOLE_EVENT_REDRAW);
}

void console_broker_failure(lib_console *console, lib_u32 generation)
{
    (void)console_broker_control(console, generation, LIB_CONSOLE_EVENT_IO_FAILURE);
}
