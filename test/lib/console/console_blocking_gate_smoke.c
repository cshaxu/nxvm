#include "../fixtures/blocking_gate_interface.h"

static base_sync_event *entered, *release_gate, *written, *detached;
#define base_sync_mutex_lock tracked_enter
#define base_sync_mutex_create tracked_create
#define base_sync_mutex_destroy tracked_destroy
#include "lib/console/console.c"
#undef base_sync_mutex_lock
#undef base_sync_mutex_create
#undef base_sync_mutex_destroy

static lib_console *object;
static lib_i32 mode;
static lib_i32 replacement_calls;
static lib_console_cell cells[80u * 25u];
static lib_console_text_frame frame = { .columns = 80u, .rows = 25u,
    .stride = 80u, .capacity = 80u * 25u, .cells = cells };
static lib_status output(void *opaque,
    lib_console *source, lib_u32 generation, const char *text, lib_size count)
{
    lib_test_assert(source == object && generation == 1u);
    (void)opaque; (void)text; (void)count;
    base_sync_event_signal(entered);
    lib_test_assert(base_sync_event_wait(release_gate, 5000) == BASE_SYNC_WAIT_SIGNALED);
    return LIB_STATUS_OK;
}
static void input(void *opaque, const lib_console_event *event)
{ (void)event; lib_test_assert(output(opaque, object, 1u, LIB_NULL, 0) == LIB_STATUS_OK); }
static lib_status frame_output(void *opaque,
    lib_console *source, lib_u32 generation, const lib_console_text_frame *value)
{
    (void)value;
    return output(opaque, source, generation, LIB_NULL, 0);
}
static lib_status replacement_text(void *opaque,
    lib_console *source, lib_u32 generation, const char *text, lib_size count)
{
    lib_test_assert(source == object && generation == 3u);
    (void)text; (void)count;
    lib_test_assert(opaque == &replacement_calls);
    ++replacement_calls;
    return LIB_STATUS_OK;
}
static lib_status replacement_frame(void *opaque,
    lib_console *source, lib_u32 generation, const lib_console_text_frame *value)
{
    (void)value;
    return replacement_text(opaque, source, generation, LIB_NULL, 0);
}
static void writer(void *unused, const base_sync_task *task)
{
    (void)task;
    (void)unused;
    if (mode == 0 || mode == 3) lib_test_assert(lib_console_write_text(object, "x", 1) == LIB_STATUS_OK);
    else if (mode == 1 || mode == 4) lib_test_assert(lib_console_write_text_frame(object, &frame) == LIB_STATUS_OK);
    else {
        lib_console_event event = { 0 };
        event.kind = LIB_CONSOLE_EVENT_RAW_KEY; event.binding_generation = 1;
        lib_test_assert(lib_console_deliver_event(object, &event) == LIB_STATUS_OK);
    }
    base_sync_event_signal(written);
}
static void detach(void *unused, const base_sync_task *task)
{
    (void)task;
    (void)unused;
    if (mode < 2) lib_console_set_output_binding(object, LIB_NULL);
    else if (mode > 2) {
        const lib_console_output_binding binding = {
            replacement_text, replacement_frame, &replacement_calls, 3u
        };
        lib_console_set_output_binding(object, &binding);
    }
    else lib_console_set_event_sink(object, LIB_NULL, LIB_NULL);
    base_sync_event_signal(detached);
}
int main(void)
{
    lib_test_assert(lib_console_create(&object) == LIB_STATUS_OK);
    const lib_u32 allocations = mutex_creates;
    lib_console_release(object);
    for (fail_mutex = 1; fail_mutex <= allocations; ++fail_mutex) {
        mutex_creates = 0;
        lib_test_assert(lib_console_create(&object) == LIB_STATUS_NO_MEMORY);
        lib_test_assert(object == LIB_NULL && live_mutexes == 0);
    }
    fail_mutex = 0;
    for (mode = 0; mode != 5; ++mode) {
        base_sync_task *a, *b;
        const lib_console_output_binding binding = { output, frame_output, LIB_NULL, 1u };
        lib_test_assert(lib_console_create(&object) == LIB_STATUS_OK);
        lib_console_set_generation(object, 1);
        lib_console_set_output_binding(object, &binding);
        lib_console_set_event_sink(object, input, LIB_NULL);
        lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &entered) == LIB_STATUS_OK);
        lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &release_gate) == LIB_STATUS_OK);
        lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &blocked) == LIB_STATUS_OK);
        lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &written) == LIB_STATUS_OK);
        lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &detached) == LIB_STATUS_OK);
        lib_test_assert(base_sync_task_create(writer, LIB_NULL, &a) == LIB_STATUS_OK);
        lib_test_assert(a && base_sync_event_wait(entered, 5000) == BASE_SYNC_WAIT_SIGNALED);
        /* Rebinding admits a new generation without waiting for an
           in-flight callback. Detach must still wait for that callback. */
        if (mode == 2) {
            lib_console_set_generation(object, 0u);
            lib_console_set_generation(object, 2u);
        }
        expected_gate = mode == 2 ? object->event_gate : object->output_lock;
        lib_test_assert(base_sync_task_create(detach, LIB_NULL, &b) == LIB_STATUS_OK);
        lib_test_assert(b && base_sync_event_wait(blocked, 5000) == BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(base_sync_event_wait(detached, 0) == BASE_SYNC_WAIT_TIMED_OUT);
        base_sync_event_signal(release_gate);
        lib_test_assert(base_sync_event_wait(written, 5000) == BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(base_sync_event_wait(detached, 5000) == BASE_SYNC_WAIT_SIGNALED);
        if (mode < 2) {
            lib_test_assert(lib_console_write_text(object, "x", 1u) == LIB_STATUS_INVALID_STATE);
            lib_test_assert(lib_console_write_text_frame(object, &frame) == LIB_STATUS_INVALID_STATE);
        } else if (mode > 2) {
            replacement_calls = 0;
            lib_test_assert(lib_console_write_text(object, "x", 1u) == LIB_STATUS_OK);
            lib_test_assert(lib_console_write_text_frame(object, &frame) == LIB_STATUS_OK);
            lib_test_assert(replacement_calls == 2);
        } else {
            lib_console_event event = { .kind = LIB_CONSOLE_EVENT_RAW_KEY, .binding_generation = 1u };
            lib_test_assert(lib_console_deliver_event(object, &event) == LIB_STATUS_OK);
            event.binding_generation = 2u;
            lib_test_assert(lib_console_deliver_event(object, &event) == LIB_STATUS_INVALID_STATE);
            base_sync_event_reset(entered);
            lib_console_set_event_sink(object, input, LIB_NULL);
            lib_test_assert(lib_console_deliver_event(object, &event) == LIB_STATUS_OK);
            lib_test_assert(base_sync_event_wait(entered, 0) == BASE_SYNC_WAIT_SIGNALED);
        }
            lib_console_release(object);
        lib_test_assert(live_mutexes == 0);
        lib_test_assert(base_sync_task_destroy(a) == LIB_STATUS_OK);
        lib_test_assert(base_sync_task_destroy(b) == LIB_STATUS_OK);
        base_sync_event_destroy(written); base_sync_event_destroy(detached);
        base_sync_event_destroy(entered); base_sync_event_destroy(release_gate); base_sync_event_destroy(blocked);
    }
    return 0;
}
