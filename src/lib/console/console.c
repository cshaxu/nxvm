#include "lib/types/memory_interface.h"
#include "lib/console/binding_interface.h"

#include "lib/types/atomic_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/base/text_interface.h"

struct lib_console {
    /* Serializes sink replacement against an in-flight event callback.
       Detaching the sink waits for that callback to return. */
    lib_base_sync_mutex *event_gate;
    lib_base_sync_mutex *output_lock;
    lib_atomic_u32 references;
    lib_console_event_sink event_sink;
    void *event_context;
    lib_console_output_binding output;
    lib_atomic_u32 binding_generation;
};

static lib_bool lib_console_event_valid(const lib_console_event *event)
{
    if (event == LIB_NULL) return LIB_FALSE;
    if (event->kind == LIB_CONSOLE_EVENT_COOKED_LINE ||
        event->kind == LIB_CONSOLE_EVENT_REJECTED_LINE)
        return event->value.line.length < LIB_CONSOLE_LINE_CAPACITY;
    return event->kind == LIB_CONSOLE_EVENT_RAW_KEY ||
        event->kind == LIB_CONSOLE_EVENT_RAW_MOUSE ||
        event->kind == LIB_CONSOLE_EVENT_IO_FAILURE ||
        event->kind == LIB_CONSOLE_EVENT_ACTIVATED ||
        event->kind == LIB_CONSOLE_EVENT_REDRAW ||
        event->kind == LIB_CONSOLE_EVENT_INPUT_RESET;
}

lib_status lib_console_create(lib_console **out_console)
{
    lib_console *console;
    lib_status status;
    if (out_console == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_console = LIB_NULL;
    console = lib_allocate_zero(1u, sizeof(*console));
    if (console == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = lib_base_sync_mutex_create(&console->event_gate);
    if (status == LIB_STATUS_OK) status = lib_base_sync_mutex_create(&console->output_lock);
    if (status != LIB_STATUS_OK) {
        lib_base_sync_mutex_destroy(console->event_gate);
        lib_release(console);
        return status;
    }
    lib_atomic_u32_initialize(&console->references, 1u);
    lib_atomic_u32_initialize(&console->binding_generation, 0u);
    *out_console = console;
    return LIB_STATUS_OK;
}

lib_console *lib_console_retain(lib_console *console)
{
    if (console == LIB_NULL) return LIB_NULL;
    (void)lib_atomic_u32_fetch_add_explicit(&console->references, 1u,
        LIB_MEMORY_ORDER_RELAXED);
    return console;
}

void lib_console_release(lib_console *console)
{
    if (console == LIB_NULL) return;
    if (lib_atomic_u32_fetch_sub_explicit(&console->references, 1u,
            LIB_MEMORY_ORDER_ACQ_REL) == 1u) {
        lib_base_sync_mutex_destroy(console->event_gate);
        lib_base_sync_mutex_destroy(console->output_lock);
        lib_release(console);
    }
}

void lib_console_set_event_sink(lib_console *console,
    lib_console_event_sink sink, void *context)
{
    lib_base_sync_mutex_lock(console->event_gate);
    console->event_sink = sink;
    console->event_context = context;
    lib_base_sync_mutex_unlock(console->event_gate);
}

void lib_console_set_output_binding(lib_console *console,
    const lib_console_output_binding *binding)
{
    const lib_console_output_binding empty = { 0 };
    lib_base_sync_mutex_lock(console->output_lock);
    console->output = binding != LIB_NULL ? *binding : empty;
    lib_base_sync_mutex_unlock(console->output_lock);
}

lib_status lib_console_deliver_event(lib_console *console,
    const lib_console_event *event)
{
    lib_status status = LIB_STATUS_OK;

    if (console == LIB_NULL || !lib_console_event_valid(event))
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_base_sync_mutex_lock(console->event_gate);
    if (event->binding_generation != 0u &&
        event->binding_generation == lib_atomic_u32_load_explicit(
            &console->binding_generation, LIB_MEMORY_ORDER_ACQUIRE)) {
        if (console->event_sink == LIB_NULL) status = LIB_STATUS_INVALID_STATE;
        else console->event_sink(console->event_context, event);
    }
    lib_base_sync_mutex_unlock(console->event_gate);
    return status;
}

void lib_console_set_generation(lib_console *console, lib_u32 generation)
{
    lib_atomic_u32_store_explicit(&console->binding_generation, generation,
        LIB_MEMORY_ORDER_RELEASE);
}

lib_status lib_console_write_text(lib_console *console,
    const char *text, lib_size length)
{
    lib_status status;
    if (console == LIB_NULL || !lib_base_text_utf8_valid_bytes(text, length))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (length == 0u) return LIB_STATUS_OK;

    lib_base_sync_mutex_lock(console->output_lock);
    status = console->output.text == LIB_NULL ? LIB_STATUS_INVALID_STATE :
        console->output.text(console->output.context, console, console->output.generation,
            text, length);
    lib_base_sync_mutex_unlock(console->output_lock);
    return status;
}

static lib_bool lib_console_frame_layout_valid(const lib_console_text_frame *frame)
{
    return frame != LIB_NULL && frame->columns != 0u && frame->rows != 0u &&
        frame->stride >= frame->columns &&
        (lib_size)frame->stride <= LIB_SIZE_MAX / frame->rows / sizeof(*frame->cells) &&
        frame->capacity >= (lib_size)frame->stride * frame->rows &&
        frame->cells != LIB_NULL;
}

lib_status lib_console_write_text_frame(lib_console *console,
    const lib_console_text_frame *frame)
{
    lib_status status;
    if (console == LIB_NULL || !lib_console_frame_layout_valid(frame))
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_base_sync_mutex_lock(console->output_lock);
    status = console->output.frame == LIB_NULL ? LIB_STATUS_INVALID_STATE :
        console->output.frame(console->output.context, console, console->output.generation,
            frame);
    lib_base_sync_mutex_unlock(console->output_lock);
    return status;
}
