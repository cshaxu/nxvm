#include "../fixtures/blocking_gate_interface.h"

static lib_fixtures_test_mutex_probe lib_console_test_mutex;

static lib_base_sync_event *lib_console_test_entered, *lib_console_test_release_gate, *lib_console_test_written, *lib_console_test_detached;
#define lib_base_sync_mutex_lock lib_fixtures_test_tracked_enter
#define lib_base_sync_mutex_create(m) lib_fixtures_test_tracked_create(&lib_console_test_mutex, m)
#define lib_base_sync_mutex_destroy(m) lib_fixtures_test_tracked_destroy(&lib_console_test_mutex, m)
#include "lib/console/console.c"
#undef lib_base_sync_mutex_lock
#undef lib_base_sync_mutex_create
#undef lib_base_sync_mutex_destroy

static lib_console *lib_console_test_object;
static lib_i32 lib_console_test_mode;
static lib_i32 lib_console_test_replacement_calls;
static lib_console_cell lib_console_test_cells[80u * 25u];
static lib_console_text_frame lib_console_test_frame = { .columns = 80u, .rows = 25u,
    .stride = 80u, .capacity = 80u * 25u, .cells = lib_console_test_cells };
static lib_status lib_console_test_output(void *opaque,
    lib_console *source, lib_u32 generation, const char *text, lib_size count)
{
    lib_test_assert(source == lib_console_test_object && generation == 1u);
    (void)opaque; (void)text; (void)count;
    lib_base_sync_event_signal(lib_console_test_entered);
    lib_test_assert(lib_base_sync_event_wait(lib_console_test_release_gate, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    return LIB_STATUS_OK;
}
static void lib_console_test_input(void *opaque, const lib_console_event *event)
{ (void)event; lib_test_assert(lib_console_test_output(opaque, lib_console_test_object, 1u, LIB_NULL, 0) == LIB_STATUS_OK); }
static lib_status lib_console_test_frame_output(void *opaque,
    lib_console *source, lib_u32 generation, const lib_console_text_frame *value)
{
    (void)value;
    return lib_console_test_output(opaque, source, generation, LIB_NULL, 0);
}
static lib_status lib_console_test_replacement_text(void *opaque,
    lib_console *source, lib_u32 generation, const char *text, lib_size count)
{
    lib_test_assert(source == lib_console_test_object && generation == 3u);
    (void)text; (void)count;
    lib_test_assert(opaque == &lib_console_test_replacement_calls);
    ++lib_console_test_replacement_calls;
    return LIB_STATUS_OK;
}
static lib_status lib_console_test_replacement_frame(void *opaque,
    lib_console *source, lib_u32 generation, const lib_console_text_frame *value)
{
    (void)value;
    return lib_console_test_replacement_text(opaque, source, generation, LIB_NULL, 0);
}
static void lib_console_test_writer(void *unused, const lib_base_sync_task *task)
{
    (void)task;
    (void)unused;
    if (lib_console_test_mode == 0 || lib_console_test_mode == 3) lib_test_assert(lib_console_write_text(lib_console_test_object, "x", 1) == LIB_STATUS_OK);
    else if (lib_console_test_mode == 1 || lib_console_test_mode == 4) lib_test_assert(lib_console_write_text_frame(lib_console_test_object, &lib_console_test_frame) == LIB_STATUS_OK);
    else {
        lib_console_event event = { 0 };
        event.kind = LIB_CONSOLE_EVENT_RAW_KEY; event.binding_generation = 1;
        lib_test_assert(lib_console_deliver_event(lib_console_test_object, &event) == LIB_STATUS_OK);
    }
    lib_base_sync_event_signal(lib_console_test_written);
}
static void lib_console_test_detach(void *unused, const lib_base_sync_task *task)
{
    (void)task;
    (void)unused;
    if (lib_console_test_mode < 2) lib_console_set_output_binding(lib_console_test_object, LIB_NULL);
    else if (lib_console_test_mode > 2) {
        const lib_console_output_binding binding = {
            lib_console_test_replacement_text, lib_console_test_replacement_frame, &lib_console_test_replacement_calls, 3u
        };
        lib_console_set_output_binding(lib_console_test_object, &binding);
    }
    else lib_console_set_event_sink(lib_console_test_object, LIB_NULL, LIB_NULL);
    lib_base_sync_event_signal(lib_console_test_detached);
}
int main(void)
{
    lib_test_assert(lib_console_create(&lib_console_test_object) == LIB_STATUS_OK);
    const lib_u32 allocations = lib_console_test_mutex.creates;
    lib_console_release(lib_console_test_object);
    for (lib_console_test_mutex.fail_at = 1; lib_console_test_mutex.fail_at <= allocations; ++lib_console_test_mutex.fail_at) {
        lib_console_test_mutex.creates = 0;
        lib_test_assert(lib_console_create(&lib_console_test_object) == LIB_STATUS_NO_MEMORY);
        lib_test_assert(lib_console_test_object == LIB_NULL && lib_console_test_mutex.live == 0);
    }
    lib_console_test_mutex.fail_at = 0;
    for (lib_console_test_mode = 0; lib_console_test_mode != 5; ++lib_console_test_mode) {
        lib_base_sync_task *a, *b;
        const lib_console_output_binding binding = { lib_console_test_output, lib_console_test_frame_output, LIB_NULL, 1u };
        lib_test_assert(lib_console_create(&lib_console_test_object) == LIB_STATUS_OK);
        lib_console_set_generation(lib_console_test_object, 1);
        lib_console_set_output_binding(lib_console_test_object, &binding);
        lib_console_set_event_sink(lib_console_test_object, lib_console_test_input, LIB_NULL);
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &lib_console_test_entered) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &lib_console_test_release_gate) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &lib_fixtures_test_blocked) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &lib_console_test_written) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &lib_console_test_detached) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_task_create(lib_console_test_writer, LIB_NULL, &a) == LIB_STATUS_OK);
        lib_test_assert(a && lib_base_sync_event_wait(lib_console_test_entered, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
        /* Rebinding admits a new generation without waiting for an
           in-flight callback. Detach must still wait for that callback. */
        if (lib_console_test_mode == 2) {
            lib_console_set_generation(lib_console_test_object, 0u);
            lib_console_set_generation(lib_console_test_object, 2u);
        }
        lib_fixtures_test_expected_gate = lib_console_test_mode == 2 ? lib_console_test_object->event_gate : lib_console_test_object->output_lock;
        lib_test_assert(lib_base_sync_task_create(lib_console_test_detach, LIB_NULL, &b) == LIB_STATUS_OK);
        lib_test_assert(b && lib_base_sync_event_wait(lib_fixtures_test_blocked, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(lib_base_sync_event_wait(lib_console_test_detached, 0) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
        lib_base_sync_event_signal(lib_console_test_release_gate);
        lib_test_assert(lib_base_sync_event_wait(lib_console_test_written, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(lib_base_sync_event_wait(lib_console_test_detached, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
        if (lib_console_test_mode < 2) {
            lib_test_assert(lib_console_write_text(lib_console_test_object, "x", 1u) == LIB_STATUS_INVALID_STATE);
            lib_test_assert(lib_console_write_text_frame(lib_console_test_object, &lib_console_test_frame) == LIB_STATUS_INVALID_STATE);
        } else if (lib_console_test_mode > 2) {
            lib_console_test_replacement_calls = 0;
            lib_test_assert(lib_console_write_text(lib_console_test_object, "x", 1u) == LIB_STATUS_OK);
            lib_test_assert(lib_console_write_text_frame(lib_console_test_object, &lib_console_test_frame) == LIB_STATUS_OK);
            lib_test_assert(lib_console_test_replacement_calls == 2);
        } else {
            lib_console_event event = { .kind = LIB_CONSOLE_EVENT_RAW_KEY, .binding_generation = 1u };
            lib_test_assert(lib_console_deliver_event(lib_console_test_object, &event) == LIB_STATUS_OK);
            event.binding_generation = 2u;
            lib_test_assert(lib_console_deliver_event(lib_console_test_object, &event) == LIB_STATUS_INVALID_STATE);
            lib_base_sync_event_reset(lib_console_test_entered);
            lib_console_set_event_sink(lib_console_test_object, lib_console_test_input, LIB_NULL);
            lib_test_assert(lib_console_deliver_event(lib_console_test_object, &event) == LIB_STATUS_OK);
            lib_test_assert(lib_base_sync_event_wait(lib_console_test_entered, 0) == LIB_BASE_SYNC_WAIT_SIGNALED);
        }
            lib_console_release(lib_console_test_object);
        lib_test_assert(lib_console_test_mutex.live == 0);
        lib_test_assert(lib_base_sync_task_destroy(a) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_task_destroy(b) == LIB_STATUS_OK);
        lib_base_sync_event_destroy(lib_console_test_written); lib_base_sync_event_destroy(lib_console_test_detached);
        lib_base_sync_event_destroy(lib_console_test_entered); lib_base_sync_event_destroy(lib_console_test_release_gate); lib_base_sync_event_destroy(lib_fixtures_test_blocked);
    }
    return 0;
}
