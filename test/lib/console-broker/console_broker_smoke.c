#include "lib/types/test_interface.h"
#include "lib/console/console_interface.h"
#include "lib/console/binding_interface.h"
#include "lib/console-broker/console_interface.h"
#include "lib/console/backend_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/types/atomic_interface.h"

struct lib_console_backend {
    lib_console *active;
    lib_console_mode mode;
    lib_u32 generation;
    lib_bool cooked_request;
};

static lib_i32 console_broker_fail_next_activation;
static lib_console_cell cells[80u * 25u];
static const lib_console_text_frame output_frame = { .columns = 80u, .rows = 25u,
    .stride = 80u, .capacity = 80u * 25u, .cells = cells };
static lib_i32 console_broker_fail_next_prepare;
static lib_i32 console_broker_fail_next_retirement;
static lib_i32 console_broker_prepare_saw_active;
static lib_bool fail_cancel;
static lib_u32 activations;
static lib_u32 deactivations, disposals;
static lib_u32 input_resets, retirement_resets, activation_attempts;
static lib_console *reset_console;
static lib_u32 reset_generation;
static lib_console_backend *test_backend;
static void activated_sink(void *context, const lib_console_event *event)
{
    (void)context;
    if (event->kind == LIB_CONSOLE_EVENT_INPUT_RESET) return;
    lib_test_assert(event->kind == LIB_CONSOLE_EVENT_ACTIVATED && event->binding_generation);
    ++activations;
}

static base_sync_event *callback_entered, *callback_release, *delivered, *retiring;

lib_status lib_console_backend_create(lib_console_backend **out_backend)
{
    static lib_console_backend backend;
    backend.active = LIB_NULL;
    test_backend = &backend;
    *out_backend = &backend;
    return LIB_STATUS_OK;
}

lib_status lib_console_backend_destroy(lib_console_backend *backend)
{
    lib_test_assert(backend->active==LIB_NULL);
    ++disposals;
    return LIB_STATUS_OK;
}

lib_status lib_console_backend_prepare(lib_console_backend *backend,
    lib_console_mode mode)
{
    if (backend != LIB_NULL && backend->active != LIB_NULL)
        console_broker_prepare_saw_active = 1;
    if (console_broker_fail_next_prepare) {
        console_broker_fail_next_prepare = 0;
        return LIB_STATUS_IO_ERROR;
    }
    return backend == LIB_NULL ||
        (mode != LIB_CONSOLE_RAW_EVENTS && mode != LIB_CONSOLE_COOKED_LINES) ?
        LIB_STATUS_INVALID_ARGUMENT : LIB_STATUS_OK;
}

lib_status lib_console_backend_activate(lib_console_backend *backend,
    lib_console *console, lib_console_mode mode, lib_u32 generation,
    lib_bool start_reader)
{
    lib_test_assert(reset_console == console && reset_generation == generation);
    ++activation_attempts;
    lib_test_assert(input_resets + retirement_resets >= activation_attempts);
    if (console_broker_fail_next_activation > 0) {
        --console_broker_fail_next_activation;
        return LIB_STATUS_IO_ERROR;
    }
    backend->active = console;
    backend->mode = mode;
    backend->generation = generation;
    if (mode == LIB_CONSOLE_RAW_EVENTS) lib_test_assert(start_reader);
    backend->cooked_request = mode == LIB_CONSOLE_COOKED_LINES && start_reader;
    return LIB_STATUS_OK;
}

lib_status lib_console_backend_deactivate(lib_console_backend *backend,
    lib_bool *out_cooked_request)
{
    ++deactivations;
    if (console_broker_fail_next_retirement) {
        console_broker_fail_next_retirement = 0;
        backend->active = LIB_NULL;
        return LIB_STATUS_IO_ERROR;
    }
    if (delivered) {
        base_sync_event_signal(retiring);
        lib_test_assert(base_sync_event_wait(delivered, 5000) == BASE_SYNC_WAIT_SIGNALED);
    }
    backend->active = LIB_NULL;
    if (out_cooked_request) *out_cooked_request = backend->cooked_request;
    backend->cooked_request = LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_status lib_console_backend_request_cooked_line(
    lib_console_backend *backend)
{
    if (backend == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    backend->cooked_request = LIB_TRUE;
    return LIB_STATUS_OK;
}

void lib_console_backend_lock_output(lib_console_backend *backend)
{ (void)backend; }
lib_status lib_console_backend_cancel_cooked_line(lib_console_backend *backend,
    lib_bool *out_completed)
{
    if (fail_cancel) return LIB_STATUS_IO_ERROR;
    *out_completed = !backend->cooked_request;
    backend->cooked_request = LIB_FALSE;
    return LIB_STATUS_OK;
}
void lib_console_backend_unlock_output(lib_console_backend *backend)
{ (void)backend; }
lib_status lib_console_backend_write_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation, const char *text,
    lib_size length)
{
    lib_console_backend *backend = context;
    (void)text;
    lib_test_assert(length != 0u);
    return lib_console_bound(backend->active, backend->generation,
        expected_console, expected_generation) ? LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
}

lib_status lib_console_backend_write_text_frame_bound(void *context,
    lib_console *expected_console, lib_u32 expected_generation,
    const lib_console_text_frame *frame)
{
    lib_console_backend *backend = context;
    lib_test_assert(frame != LIB_NULL);
    return lib_console_bound(backend->active, backend->generation,
        expected_console, expected_generation) ? LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
}

typedef struct console_broker_replace_probe {
    console_broker *broker;
    lib_console *old_console;
    lib_console *next_console;
    lib_status status;
    base_sync_event *finished;
} console_broker_replace_probe;

static void console_broker_blocking_sink(void *opaque,
    const lib_console_event *event)
{
    (void)opaque;
    lib_test_assert(event != LIB_NULL);
    base_sync_event_signal(callback_entered);
    lib_test_assert(base_sync_event_wait(callback_release, 5000) ==
        BASE_SYNC_WAIT_SIGNALED);
}

static void console_broker_deliver_old(void *opaque, const base_sync_task *task)
{
    (void)task;
    lib_console *console = (lib_console *)opaque;
    lib_console_event event = { 0 };
    event.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    event.binding_generation = 1u;
    event.value.raw_key.virtual_key = 'X';
    event.value.raw_key.pressed = LIB_TRUE;
    lib_test_assert(lib_console_deliver_event(console, &event) == LIB_STATUS_OK);
    base_sync_event_signal(delivered);
}

static void console_broker_replace_thread(void *opaque, const base_sync_task *task)
{
    (void)task;
    console_broker_replace_probe *probe = (console_broker_replace_probe *)opaque;
    probe->status = console_broker_replace(probe->broker, probe->old_console,
        probe->next_console, LIB_CONSOLE_RAW_EVENTS);
    base_sync_event_signal(probe->finished);
}

static base_sync_event *cleanup_entered, *cleanup_release, *replacement_attempted;
static lib_console *cleanup_console;
static lib_atomic_i32 transaction_held;
static void tracked_output_binding(lib_console *console,
    const lib_console_output_binding *binding)
{
    if (console == cleanup_console && binding == LIB_NULL) {
        base_sync_event_signal(cleanup_entered);
        lib_test_assert(base_sync_event_wait(cleanup_release, 5000) == BASE_SYNC_WAIT_SIGNALED);
    }
    lib_console_set_output_binding(console, binding);
}
static void tracked_lock(base_sync_mutex *mutex)
{
    /* Only the reverse replacement enters while forward cleanup is parked. */
    if (replacement_attempted) {
        lib_test_assert(lib_atomic_i32_load_explicit(&transaction_held, LIB_MEMORY_ORDER_ACQUIRE));
        base_sync_event_signal(replacement_attempted);
    }
    base_sync_mutex_lock(mutex);
    lib_atomic_i32_store_explicit(&transaction_held, 1, LIB_MEMORY_ORDER_RELEASE);
}
static void tracked_unlock(base_sync_mutex *mutex)
{
    lib_atomic_i32_store_explicit(&transaction_held, 0, LIB_MEMORY_ORDER_RELEASE);
    base_sync_mutex_unlock(mutex);
}
#define base_sync_mutex_lock tracked_lock
#define base_sync_mutex_unlock tracked_unlock
#define lib_console_set_output_binding tracked_output_binding
static lib_status tracked_control(lib_console *console, lib_u32 generation, lib_console_event_kind kind)
{
    if (kind == LIB_CONSOLE_EVENT_INPUT_RESET) {
        lib_test_assert(test_backend->active == LIB_NULL); /* Old reader already quiesced. */
        reset_console = console;
        reset_generation = generation;
        if (test_backend->generation != 0u && generation == test_backend->generation)
            ++retirement_resets;
        else ++input_resets;
    }
    return lib_console_control(console, generation, kind);
}
#define lib_console_control tracked_control
#include "lib/console-broker/console.c"
#undef lib_console_control
#undef base_sync_mutex_lock
#undef base_sync_mutex_unlock
#undef lib_console_set_output_binding

static base_sync_event *new_event(void)
{
    base_sync_event *event;
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_MANUAL_RESET, &event) == LIB_STATUS_OK);
    return event;
}

static void finish_replacement(base_sync_task *task, console_broker_replace_probe *probe)
{
    lib_test_assert(base_sync_event_wait(probe->finished, 5000) == BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(base_sync_task_destroy(task) == LIB_STATUS_OK);
    lib_test_assert(probe->status == LIB_STATUS_OK);
    base_sync_event_destroy(probe->finished);
}

static void check_serial_cleanup(void)
{
    console_broker *broker;
    lib_console *a, *b;
    lib_test_assert(lib_console_create(&a) == LIB_STATUS_OK);
    lib_test_assert(lib_console_create(&b) == LIB_STATUS_OK);
    lib_test_assert(console_broker_create(a, LIB_CONSOLE_RAW_EVENTS, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(console_broker_create(a, LIB_CONSOLE_RAW_EVENTS, &broker) == LIB_STATUS_OK);
    cleanup_entered = new_event();
    cleanup_release = new_event();
    cleanup_console = a;
    base_sync_task *first, *second;
    console_broker_replace_probe forward = { broker, a, b, LIB_STATUS_INVALID_STATE, new_event() };
    console_broker_replace_probe reverse = { broker, b, a, LIB_STATUS_INVALID_STATE, new_event() };
    lib_test_assert(base_sync_task_create(console_broker_replace_thread, &forward, &first) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(cleanup_entered, 5000) == BASE_SYNC_WAIT_SIGNALED);
    replacement_attempted = new_event();
    lib_test_assert(base_sync_task_create(console_broker_replace_thread, &reverse, &second) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(replacement_attempted, 5000) == BASE_SYNC_WAIT_SIGNALED);
    base_sync_event_signal(cleanup_release);
    finish_replacement(first, &forward);
    finish_replacement(second, &reverse);
    lib_test_assert(lib_console_write_text(a, "a", 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(a, &output_frame) == LIB_STATUS_OK);
    cleanup_console = LIB_NULL;
    base_sync_event_destroy(replacement_attempted);
    replacement_attempted = LIB_NULL;
    console_broker_destroy(broker);
    lib_console_release(a); lib_console_release(b);
    base_sync_event_destroy(cleanup_entered);
    base_sync_event_destroy(cleanup_release);
}

int main(void)
{
    lib_console *first = LIB_NULL;
    lib_console *second = LIB_NULL;
    console_broker *broker = LIB_NULL;
    console_broker *second_broker = LIB_NULL;
    lib_bool completed;

    lib_test_assert(lib_console_create(&first) == LIB_STATUS_OK);
    lib_test_assert(lib_console_create(&second) == LIB_STATUS_OK);
    lib_test_assert(console_broker_create(first, (lib_console_mode)99, &broker) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(broker == LIB_NULL);
    console_broker_fail_next_activation=1;
    lib_test_assert(console_broker_create(first, LIB_CONSOLE_RAW_EVENTS,
        &broker)==LIB_STATUS_IO_ERROR);
    lib_test_assert(!broker && deactivations==1 && disposals==1);
    console_broker_fail_next_activation = console_broker_fail_next_retirement = 1;
    lib_test_assert(console_broker_create(first, LIB_CONSOLE_RAW_EVENTS,
        &broker) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!broker && deactivations == 2 && disposals == 2);
    lib_test_assert(lib_console_write_text(first,"x",1)==LIB_STATUS_INVALID_STATE);
    lib_console_set_event_sink(first, activated_sink, LIB_NULL);
    lib_test_assert(console_broker_create(first, LIB_CONSOLE_COOKED_LINES,
        &broker) == LIB_STATUS_OK);
    lib_test_assert(console_broker_replace(broker, first, second, (lib_console_mode)99) ==
        LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(activations == 1);
    lib_test_assert(console_broker_request_cooked_line(broker, second) ==
        LIB_STATUS_INVALID_STATE);
    lib_test_assert(console_broker_request_cooked_line(broker, first) ==
        LIB_STATUS_OK);
    lib_test_assert(console_broker_cancel_cooked_line(broker, second, &completed) ==
        LIB_STATUS_INVALID_STATE && broker->backend->cooked_request);
    lib_test_assert(console_broker_cancel_cooked_line(broker, first, &completed) ==
        LIB_STATUS_OK && !completed && !broker->backend->cooked_request);
    lib_test_assert(console_broker_request_cooked_line(broker, first) == LIB_STATUS_OK);
    console_broker_fail_next_activation = 1;
    lib_test_assert(console_broker_replace(broker, first, second,
        LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_IO_ERROR);
    lib_test_assert(broker->backend->active == first && broker->backend->cooked_request);
    lib_test_assert(activations == 2);
    broker->backend->cooked_request = LIB_FALSE; /* A delivered line is not restarted. */
    console_broker_fail_next_activation = 1;
    lib_test_assert(console_broker_replace(broker, first, second,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
    lib_test_assert(broker->backend->active == first && !broker->backend->cooked_request);
    lib_test_assert(activations == 3);
    lib_console_set_event_sink(first, LIB_NULL, LIB_NULL);
    lib_test_assert(console_broker_create(second, LIB_CONSOLE_RAW_EVENTS,
        &second_broker) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(second_broker == LIB_NULL);
    lib_test_assert(lib_console_write_text(first, "a", 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(first, &output_frame) == LIB_STATUS_OK);
    lib_test_assert(console_broker_replace(broker, first, second,
        LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_OK);
    lib_test_assert(console_broker_prepare_saw_active);
    lib_test_assert(lib_console_write_text(first, "a", 1u) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_write_text_frame(first, &output_frame) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(second, &output_frame) == LIB_STATUS_OK);
    /* Failed retirement must not start the next reader. */
    lib_u32 resets_before_failure;
    {
        console_broker_fail_next_retirement = 1;
        resets_before_failure = input_resets;
        lib_u32 attempts_before_failure = activation_attempts;
        lib_test_assert(console_broker_replace(broker, second, first,
            LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
        lib_test_assert(!console_broker_fail_next_retirement);
        lib_test_assert(activation_attempts == attempts_before_failure);
        lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(lib_console_write_text_frame(second, &output_frame) == LIB_STATUS_INVALID_STATE);
        lib_test_assert(input_resets == resets_before_failure);
        lib_test_assert(console_broker_replace(broker, second, first,
            LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_INVALID_STATE);
        console_broker_destroy(broker);
        broker = LIB_NULL;
    }

    /* The one native path is mode-agnostic: all four replacement pairs use
       the same retirement-before-activation contract. */
    lib_test_assert(console_broker_create(second, LIB_CONSOLE_RAW_EVENTS,
        &broker) == LIB_STATUS_OK);
    lib_test_assert(console_broker_replace(broker, second, first,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_OK);
    lib_test_assert(console_broker_replace(broker, first, second,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_OK);
    lib_test_assert(console_broker_replace(broker, second, first,
        LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_OK);
    lib_test_assert(console_broker_replace(broker, first, second,
        LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_OK);
    console_broker_fail_next_prepare = 1;
    resets_before_failure = input_resets;
    console_broker_prepare_saw_active = 0;
    lib_test_assert(console_broker_replace(broker, second, first,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
    /* Preflight failure did not stop or detach the old current object. */
    lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(second, &output_frame) == LIB_STATUS_OK);
    lib_test_assert(console_broker_prepare_saw_active);
    lib_test_assert(input_resets == resets_before_failure);
    console_broker_fail_next_activation = 1;
    lib_test_assert(console_broker_replace(broker, second, first,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_OK);
    lib_test_assert(lib_console_write_text_frame(second, &output_frame) == LIB_STATUS_OK);
    /* If the next reader and the mandatory old-reader restoration both fail,
       the broker is terminally broken rather than falsely advertising old as
       Current. The application must stop; a later replacement cannot revive
       an indeterminate native Console transaction. */
    console_broker_fail_next_activation = 2;
    lib_test_assert(console_broker_replace(broker, second, first,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_write_text_frame(second, &output_frame) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(console_broker_replace(broker, second, first,
        LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_INVALID_STATE);
    console_broker_destroy(broker);
    lib_test_assert(lib_console_write_text(second, "b", 1u) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_console_write_text_frame(second, &output_frame) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(console_broker_create(first, LIB_CONSOLE_COOKED_LINES,
        &second_broker) == LIB_STATUS_OK);
    lib_test_assert(console_broker_request_cooked_line(second_broker, first) == LIB_STATUS_OK);
    fail_cancel = LIB_TRUE;
    lib_test_assert(console_broker_cancel_cooked_line(second_broker, first, &completed) == LIB_STATUS_IO_ERROR);
    fail_cancel = LIB_FALSE;
    lib_test_assert(console_broker_request_cooked_line(second_broker, first) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(console_broker_cancel_cooked_line(second_broker, first, &completed) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(console_broker_replace(second_broker, first, second,
        LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(console_broker_destroy(second_broker) == LIB_STATUS_OK);
    lib_test_assert(retirement_resets != 0u);
    /* A replacement models a reader join: the new Current Console cannot be
       committed while the old reader's callback remains in flight. */
    lib_test_assert(console_broker_create(first, LIB_CONSOLE_RAW_EVENTS,
        &broker) == LIB_STATUS_OK);
    lib_console_set_event_sink(first, console_broker_blocking_sink, LIB_NULL);
    callback_entered = new_event();
    callback_release = new_event();
    retiring = new_event();
    delivered = new_event();
    base_sync_task *delivery, *replacement;
    console_broker_replace_probe probe = { broker, first, second, LIB_STATUS_INVALID_STATE, new_event() };
    lib_test_assert(base_sync_task_create(console_broker_deliver_old, first, &delivery) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(callback_entered, 5000) == BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(base_sync_task_create(console_broker_replace_thread, &probe, &replacement) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_wait(retiring, 5000) == BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(base_sync_event_wait(probe.finished, 0u) == BASE_SYNC_WAIT_TIMED_OUT);
    base_sync_event_signal(callback_release);
    finish_replacement(replacement, &probe);
    lib_test_assert(base_sync_task_destroy(delivery) == LIB_STATUS_OK);
    base_sync_event_destroy(delivered);
    delivered = LIB_NULL;
    base_sync_event_destroy(callback_entered);
    base_sync_event_destroy(callback_release);
    base_sync_event_destroy(retiring);
    console_broker_destroy(broker);
    lib_console_release(first);
    lib_console_release(second);
    check_serial_cleanup();
    return 0;
}
