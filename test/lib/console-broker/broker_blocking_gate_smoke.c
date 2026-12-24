#include "../fixtures/blocking_gate_interface.h"
#include "../console/output_gate_interface.h"

static base_sync_event *done;
#define base_sync_mutex_lock tracked_enter
#include "lib/console-broker/console.c"
#undef base_sync_mutex_lock

static lib_console_backend *backend;
static console_broker broker;
static lib_i32 mode;

static void lock_consumer(void *unused, const base_sync_task *task)
{
    (void)unused; (void)task;
    if (mode == 1) {
        lib_console_backend_lock_output(backend);
        lib_console_backend_unlock_output(backend);
    } else {
        lib_test_assert(console_broker_request_cooked_line(&broker, broker.current.console) == LIB_STATUS_INVALID_STATE);
    }
    lib_test_assert(base_sync_event_signal(done) == LIB_STATUS_OK);
}

int main(void)
{
    base_sync_mutex *gate;
    lib_test_assert(lib_console_create(&broker.current.console) == LIB_STATUS_OK);
    lib_test_assert(tracked_create(&gate) == LIB_STATUS_OK);
    backend = test_output_gate(gate, tracked_enter);
    lib_test_assert(tracked_create(&broker.transaction_lock) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &blocked) == LIB_STATUS_OK);
    lib_test_assert(base_sync_event_create(BASE_SYNC_EVENT_AUTO_RESET, &done) == LIB_STATUS_OK);
    for (mode = 1; mode < 3; ++mode) {
        base_sync_task *thread;
        base_sync_mutex *held = mode == 1 ? gate : broker.transaction_lock;
        expected_gate = held;
        base_sync_mutex_lock(held);
        lib_test_assert(base_sync_task_create(lock_consumer, LIB_NULL, &thread) == LIB_STATUS_OK);
        lib_test_assert(base_sync_event_wait(blocked, 5000) == BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(base_sync_event_wait(done, 0) == BASE_SYNC_WAIT_TIMED_OUT);
        base_sync_mutex_unlock(held);
        lib_test_assert(base_sync_event_wait(done, 5000) == BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(base_sync_task_destroy(thread) == LIB_STATUS_OK);
    }
    base_sync_event_destroy(done);
    base_sync_event_destroy(blocked);
    lib_console_release(broker.current.console);
    tracked_destroy(gate);
    tracked_destroy(broker.transaction_lock);
    lib_test_assert(live_mutexes == 0);
    return 0;
}
