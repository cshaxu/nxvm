#include "lib/types/test_interface.h"
#include "lib/console/console_interface.h"
#include "lib/console/binding_interface.h"
#include "lib/console-broker/console_interface.h"
#include "lib/console/backend_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/types/atomic_interface.h"

#include "../console/reader_probe_interface.h"
static lib_console_cell lib_console_broker_test_cells[80u * 25u];
static const lib_console_text_frame lib_console_broker_test_output_frame = { .columns = 80u, .rows = 25u,
    .stride = 80u, .capacity = 80u * 25u, .cells = lib_console_broker_test_cells };
static lib_u32 lib_console_broker_test_activations;
static void lib_console_broker_test_activated_sink(void *context, const lib_console_event *event)
{
    (void)context;
    if (event->kind == LIB_CONSOLE_EVENT_INPUT_RESET) return;
    lib_test_assert(event->kind == LIB_CONSOLE_EVENT_ACTIVATED && event->binding_generation);
    ++lib_console_broker_test_activations;
}

static lib_base_sync_event *lib_console_broker_test_callback_entered, *lib_console_broker_test_callback_release;

typedef struct lib_console_broker_test_replace_probe {
    lib_console_broker *broker;
    lib_console *old_console;
    lib_console *next_console;
    lib_status status;
    lib_base_sync_event *finished;
} lib_console_broker_test_replace_probe;

static void lib_console_broker_test_blocking_sink(void *opaque,
    const lib_console_event *event)
{
    (void)opaque;
    lib_test_assert(event != LIB_NULL);
    lib_base_sync_event_signal(lib_console_broker_test_callback_entered);
    lib_test_assert(lib_base_sync_event_wait(lib_console_broker_test_callback_release, 5000) ==
        LIB_BASE_SYNC_WAIT_SIGNALED);
}

static void lib_console_broker_test_deliver_old(void *opaque, const lib_base_sync_task *task)
{
    (void)task;
    lib_console *console = (lib_console *)opaque;
    lib_console_event event = { 0 };
    event.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    event.binding_generation = 1u;
    event.value.raw_key.virtual_key = 'X';
    event.value.raw_key.pressed = LIB_TRUE;
    lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_OK);
    lib_base_sync_event_signal(lib_console_test_reader_delivered);
}

static void lib_console_broker_test_replace_thread(void *opaque, const lib_base_sync_task *task)
{
    (void)task;
    lib_console_broker_test_replace_probe *probe = (lib_console_broker_test_replace_probe *)opaque;
    probe->status = lib_console_broker_replace(probe->broker, probe->old_console,
        probe->next_console, LIB_CONSOLE_RAW_EVENTS);
    lib_base_sync_event_signal(probe->finished);
}

static lib_base_sync_event *lib_console_broker_test_cleanup_entered, *lib_console_broker_test_cleanup_release, *lib_console_broker_test_replacement_attempted;
static lib_console *lib_console_broker_test_cleanup_console;
static lib_atomic_i32 lib_console_broker_test_transaction_held;
static void lib_console_broker_test_tracked_output_binding(lib_console *console,
    const lib_console_output_binding *binding)
{
    if (console == lib_console_broker_test_cleanup_console && binding == LIB_NULL) {
        lib_base_sync_event_signal(lib_console_broker_test_cleanup_entered);
        lib_test_assert(lib_base_sync_event_wait(lib_console_broker_test_cleanup_release, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    }
    lib_console_set_output_binding(console, binding);
}
static void lib_console_broker_test_tracked_lock(lib_base_sync_mutex *mutex)
{
    /* Only the reverse replacement enters while forward cleanup is parked. */
    if (lib_console_broker_test_replacement_attempted) {
        lib_test_assert(lib_atomic_i32_load_explicit(&lib_console_broker_test_transaction_held, LIB_MEMORY_ORDER_ACQUIRE));
        lib_base_sync_event_signal(lib_console_broker_test_replacement_attempted);
    }
    lib_base_sync_mutex_lock(mutex);
    lib_atomic_i32_store_explicit(&lib_console_broker_test_transaction_held, 1, LIB_MEMORY_ORDER_RELEASE);
}
static void lib_console_broker_test_tracked_unlock(lib_base_sync_mutex *mutex)
{
    lib_atomic_i32_store_explicit(&lib_console_broker_test_transaction_held, 0, LIB_MEMORY_ORDER_RELEASE);
    lib_base_sync_mutex_unlock(mutex);
}
#define lib_base_sync_mutex_lock lib_console_broker_test_tracked_lock
#define lib_base_sync_mutex_unlock lib_console_broker_test_tracked_unlock
#define lib_console_set_output_binding lib_console_broker_test_tracked_output_binding
#include "lib/console-broker/console.c"
#undef lib_console_control
#undef lib_base_sync_mutex_lock
#undef lib_base_sync_mutex_unlock
#undef lib_console_set_output_binding

static lib_base_sync_event *lib_console_broker_test_new_event(void)
{
    lib_base_sync_event *event;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &event) == LIB_STATUS_OK);
    return event;
}

static void lib_console_broker_test_finish_replacement(lib_base_sync_task *task, lib_console_broker_test_replace_probe *probe)
{
    lib_test_assert(lib_base_sync_event_wait(probe->finished, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_task_destroy(task) == LIB_STATUS_OK);
    lib_test_assert(probe->status == LIB_STATUS_OK);
    lib_base_sync_event_destroy(probe->finished);
}

static void lib_console_broker_test_check_serial_cleanup(void)
{
    lib_console_broker *broker;
    lib_console *a, *b;
    lib_test_assert(lib_console_create(&a) == LIB_STATUS_OK);
    lib_test_assert(lib_console_create(&b) == LIB_STATUS_OK);
    lib_test_assert(lib_console_broker_create(a, LIB_CONSOLE_RAW_EVENTS, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_console_broker_create(a, LIB_CONSOLE_RAW_EVENTS, &broker) == LIB_STATUS_OK);
    lib_console_broker_test_cleanup_entered = lib_console_broker_test_new_event();
    lib_console_broker_test_cleanup_release = lib_console_broker_test_new_event();
    lib_console_broker_test_cleanup_console = a;
    lib_base_sync_task *first, *second;
    lib_console_broker_test_replace_probe forward = { broker, a, b, LIB_STATUS_INVALID_STATE, lib_console_broker_test_new_event() };
    lib_console_broker_test_replace_probe reverse = { broker, b, a, LIB_STATUS_INVALID_STATE, lib_console_broker_test_new_event() };
    lib_test_assert(lib_base_sync_task_create(lib_console_broker_test_replace_thread, &forward, &first) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_console_broker_test_cleanup_entered, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_console_broker_test_replacement_attempted = lib_console_broker_test_new_event();
    lib_test_assert(lib_base_sync_task_create(lib_console_broker_test_replace_thread, &reverse, &second) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_console_broker_test_replacement_attempted, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_base_sync_event_signal(lib_console_broker_test_cleanup_release);
    lib_console_broker_test_finish_replacement(first, &forward);
    lib_console_broker_test_finish_replacement(second, &reverse);
    lib_test_assert(lib_console_write_text(a, "a", 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(a, &lib_console_broker_test_output_frame) == LIB_STATUS_OK);
    lib_console_broker_test_cleanup_console = LIB_NULL;
    lib_base_sync_event_destroy(lib_console_broker_test_replacement_attempted);
    lib_console_broker_test_replacement_attempted = LIB_NULL;
    lib_console_broker_destroy(broker);
    lib_console_release(a); lib_console_release(b);
    lib_base_sync_event_destroy(lib_console_broker_test_cleanup_entered);
    lib_base_sync_event_destroy(lib_console_broker_test_cleanup_release);
}

int main(void)
{
    lib_console *first = LIB_NULL;
    lib_console *second = LIB_NULL;
    lib_console_broker *broker = LIB_NULL;
    lib_console_broker *second_broker = LIB_NULL;
    lib_bool completed;

    lib_test_assert(lib_console_create(&first) == LIB_STATUS_OK);
    lib_test_assert(lib_console_create(&second) == LIB_STATUS_OK);
    lib_test_assert(lib_console_broker_create(first, (lib_console_mode)99, &broker) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(broker == LIB_NULL);
    lib_console_test_reader_fail_next_activation=1;
    lib_test_assert(lib_console_broker_create(first, LIB_CONSOLE_RAW_EVENTS,
        &broker)==LIB_STATUS_IO_ERROR);
    lib_test_assert(!broker && lib_console_test_reader_deactivations==1 && lib_console_test_reader_disposals==1);
    lib_console_test_reader_fail_next_activation = lib_console_test_reader_fail_next_retirement = 1;
    lib_test_assert(lib_console_broker_create(first, LIB_CONSOLE_RAW_EVENTS,
        &broker) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!broker && lib_console_test_reader_deactivations == 2 && lib_console_test_reader_disposals == 2);
    lib_test_assert(lib_console_write_text(first,"x",1)==LIB_STATUS_INVALID_STATE);
    lib_console_set_event_sink(first, lib_console_broker_test_activated_sink, LIB_NULL);
    lib_test_assert(lib_console_broker_create(first, LIB_CONSOLE_COOKED_LINES,
        &broker) == LIB_STATUS_OK);
    lib_test_assert(lib_console_broker_replace(broker, first, second, (lib_console_mode)99) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(lib_console_broker_test_activations == 1);
    lib_test_assert(lib_console_broker_request_cooked_line(broker, second) ==
        LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_broker_request_cooked_line(broker, first) ==
        LIB_STATUS_OK);
    lib_test_assert(lib_console_broker_cancel_cooked_line(broker, first, LIB_NULL) ==
        LIB_STATUS_INVALID_ARGUMENT);
    completed = LIB_TRUE;
    lib_test_assert(lib_console_broker_cancel_cooked_line(LIB_NULL, first, &completed) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(!completed);
    completed = LIB_TRUE;
    lib_test_assert(lib_console_broker_cancel_cooked_line(broker, second, &completed) ==
        LIB_STATUS_INVALID_STATE && broker->backend->cooked_request);
    lib_test_assert(!completed);
    lib_test_assert(lib_console_broker_cancel_cooked_line(broker, first, &completed) ==
        LIB_STATUS_OK && !completed && !broker->backend->cooked_request);
    lib_test_assert(lib_console_broker_request_cooked_line(broker, first) == LIB_STATUS_OK);
    lib_console_test_reader_fail_next_activation = 1;
    lib_test_assert(lib_console_broker_replace(broker, first, second,
        LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_IO_ERROR);
    lib_test_assert(broker->backend->active == first && broker->backend->cooked_request);
    lib_test_assert(lib_console_broker_test_activations == 2);
    broker->backend->cooked_request = LIB_FALSE; /* A delivered line is not restarted. */
    lib_console_test_reader_fail_next_activation = 1;
    lib_test_assert(lib_console_broker_replace(broker, first, second,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
    lib_test_assert(broker->backend->active == first && !broker->backend->cooked_request);
    lib_test_assert(lib_console_broker_test_activations == 3);
    lib_console_set_event_sink(first, LIB_NULL, LIB_NULL);
    lib_test_assert(lib_console_broker_create(second, LIB_CONSOLE_RAW_EVENTS,
        &second_broker) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(second_broker == LIB_NULL);
    lib_test_assert(lib_console_write_text(first, "a", 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(first, &lib_console_broker_test_output_frame) == LIB_STATUS_OK);
    lib_test_assert(lib_console_broker_replace(broker, first, second,
        LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_OK);
    lib_test_assert(lib_console_test_reader_prepare_saw_active);
    lib_test_assert(lib_console_write_text(first, "a", 1u) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_write_text_frame(first, &lib_console_broker_test_output_frame) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(second, &lib_console_broker_test_output_frame) == LIB_STATUS_OK);
    /* Failed retirement must not start the next reader. */
    lib_u32 resets_before_failure;
    {
        lib_console_test_reader_fail_next_retirement = 1;
        resets_before_failure = lib_console_test_reader_input_resets;
        lib_u32 attempts_before_failure = lib_console_test_reader_activation_attempts;
        lib_test_assert(lib_console_broker_replace(broker, second, first,
            LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
        lib_test_assert(!lib_console_test_reader_fail_next_retirement);
        lib_test_assert(lib_console_test_reader_activation_attempts == attempts_before_failure);
        lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(lib_console_write_text_frame(second, &lib_console_broker_test_output_frame) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(lib_console_test_reader_input_resets == resets_before_failure);
        lib_test_assert(lib_console_broker_replace(broker, second, first,
            LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_INVALID_STATE);
        lib_console_broker_destroy(broker);
        broker = LIB_NULL;
    }

    /* The one native path is mode-agnostic: all four replacement pairs use
       the same retirement-before-activation contract. */
    lib_test_assert(lib_console_broker_create(second, LIB_CONSOLE_RAW_EVENTS,
        &broker) == LIB_STATUS_OK);
    lib_test_assert(lib_console_broker_replace(broker, second, first,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_OK);
    lib_test_assert(lib_console_broker_replace(broker, first, second,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_OK);
    lib_test_assert(lib_console_broker_replace(broker, second, first,
        LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_OK);
    lib_test_assert(lib_console_broker_replace(broker, first, second,
        LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_OK);
    lib_console_test_reader_fail_next_prepare = 1;
    resets_before_failure = lib_console_test_reader_input_resets;
    lib_console_test_reader_prepare_saw_active = 0;
    lib_test_assert(lib_console_broker_replace(broker, second, first,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
    /* Preflight failure did not stop or detach the old current object. */
    lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(second, &lib_console_broker_test_output_frame) == LIB_STATUS_OK);
    lib_test_assert(lib_console_test_reader_prepare_saw_active);
    lib_test_assert(lib_console_test_reader_input_resets == resets_before_failure);
    lib_console_test_reader_fail_next_activation = 1;
    lib_test_assert(lib_console_broker_replace(broker, second, first,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(second, &lib_console_broker_test_output_frame) == LIB_STATUS_OK);
    /* If the next reader and the mandatory old-reader restoration both fail,
       the broker is terminally broken rather than falsely advertising old as
       Current. The application must stop; a later replacement cannot revive
       an indeterminate native Console transaction. */
    lib_console_test_reader_fail_next_activation = 2;
    lib_test_assert(lib_console_broker_replace(broker, second, first,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_write_text_frame(second, &lib_console_broker_test_output_frame) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_broker_replace(broker, second, first,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_INVALID_STATE);
    lib_console_broker_destroy(broker);
    lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_write_text_frame(second, &lib_console_broker_test_output_frame) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_broker_create(first, LIB_CONSOLE_COOKED_LINES,
        &second_broker) == LIB_STATUS_OK);
    lib_test_assert(lib_console_broker_request_cooked_line(second_broker, first) == LIB_STATUS_OK);
    lib_console_test_reader_fail_cancel = LIB_TRUE;
    lib_test_assert(lib_console_broker_cancel_cooked_line(second_broker, first, &completed) == LIB_STATUS_IO_ERROR);
    lib_console_test_reader_fail_cancel = LIB_FALSE;
    lib_test_assert(lib_console_broker_request_cooked_line(second_broker, first) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_broker_cancel_cooked_line(second_broker, first, &completed) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_broker_replace(second_broker, first, second,
        LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_broker_destroy(second_broker) == LIB_STATUS_OK);
    lib_test_assert(lib_console_test_reader_retirement_resets != 0u);
    /* A replacement models a reader join: the new Current Console cannot be
       committed while the old reader's callback remains in flight. */
    lib_test_assert(lib_console_broker_create(first, LIB_CONSOLE_RAW_EVENTS,
        &broker) == LIB_STATUS_OK);
    lib_console_set_event_sink(first, lib_console_broker_test_blocking_sink, LIB_NULL);
    lib_console_broker_test_callback_entered = lib_console_broker_test_new_event();
    lib_console_broker_test_callback_release = lib_console_broker_test_new_event();
    lib_console_test_reader_retiring = lib_console_broker_test_new_event();
    lib_console_test_reader_delivered = lib_console_broker_test_new_event();
    lib_base_sync_task *delivery, *replacement;
    lib_console_broker_test_replace_probe probe = { broker, first, second, LIB_STATUS_INVALID_STATE, lib_console_broker_test_new_event() };
    lib_test_assert(lib_base_sync_task_create(lib_console_broker_test_deliver_old, first, &delivery) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_console_broker_test_callback_entered, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_task_create(lib_console_broker_test_replace_thread, &probe, &replacement) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_console_test_reader_retiring, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_wait(probe.finished, 0u) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_base_sync_event_signal(lib_console_broker_test_callback_release);
    lib_console_broker_test_finish_replacement(replacement, &probe);
    lib_test_assert(lib_base_sync_task_destroy(delivery) == LIB_STATUS_OK);
    lib_base_sync_event_destroy(lib_console_test_reader_delivered);
    lib_console_test_reader_delivered = LIB_NULL;
    lib_base_sync_event_destroy(lib_console_broker_test_callback_entered);
    lib_base_sync_event_destroy(lib_console_broker_test_callback_release);
    lib_base_sync_event_destroy(lib_console_test_reader_retiring);
    lib_console_broker_destroy(broker);
    lib_console_release(first);
    lib_console_release(second);
    lib_console_broker_test_check_serial_cleanup();
    return 0;
}
