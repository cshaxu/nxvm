#include "../fixtures/blocking_gate_interface.h"

static lib_fixtures_test_mutex_probe lib_console_broker_test_mutex;
#include "../console/output_gate_interface.h"

static lib_base_sync_event *lib_console_broker_test_done;
#define lib_base_sync_mutex_lock lib_fixtures_test_tracked_enter
#include "lib/console-broker/console.c"
#undef lib_base_sync_mutex_lock

static lib_console_backend *lib_console_broker_test_backend;
static lib_console_broker lib_console_broker_test_broker;
static lib_i32 lib_console_broker_test_mode;

static void lib_console_broker_test_lock_consumer(void *unused, const lib_base_sync_task *task)
{
    (void)unused; (void)task;
    if (lib_console_broker_test_mode == 1) {
        lib_console_backend_lock_output(lib_console_broker_test_backend);
        lib_console_backend_unlock_output(lib_console_broker_test_backend);
    } else {
        lib_test_assert(lib_console_broker_request_cooked_line(&lib_console_broker_test_broker, lib_console_broker_test_broker.current.console) == LIB_STATUS_INVALID_STATE);
    }
    lib_test_assert(lib_base_sync_event_signal(lib_console_broker_test_done) == LIB_STATUS_OK);
}

int main(void)
{
    lib_base_sync_mutex *gate;
    lib_test_assert(lib_console_create(&lib_console_broker_test_broker.current.console) == LIB_STATUS_OK);
    lib_test_assert(lib_fixtures_test_tracked_create(&lib_console_broker_test_mutex, &gate) == LIB_STATUS_OK);
    lib_console_broker_test_backend = lib_console_test_output_gate(gate, lib_fixtures_test_tracked_enter);
    lib_test_assert(lib_fixtures_test_tracked_create(&lib_console_broker_test_mutex, &lib_console_broker_test_broker.transaction_lock) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &lib_fixtures_test_blocked) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &lib_console_broker_test_done) == LIB_STATUS_OK);
    for (lib_console_broker_test_mode = 1; lib_console_broker_test_mode < 3; ++lib_console_broker_test_mode) {
        lib_base_sync_task *thread;
        lib_base_sync_mutex *held = lib_console_broker_test_mode == 1 ? gate : lib_console_broker_test_broker.transaction_lock;
        lib_fixtures_test_expected_gate = held;
        lib_base_sync_mutex_lock(held);
        lib_test_assert(lib_base_sync_task_create(lib_console_broker_test_lock_consumer, LIB_NULL, &thread) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_wait(lib_fixtures_test_blocked, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(lib_base_sync_event_wait(lib_console_broker_test_done, 0) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
        lib_base_sync_mutex_unlock(held);
        lib_test_assert(lib_base_sync_event_wait(lib_console_broker_test_done, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
        lib_test_assert(lib_base_sync_task_destroy(thread) == LIB_STATUS_OK);
    }
    lib_base_sync_event_destroy(lib_console_broker_test_done);
    lib_base_sync_event_destroy(lib_fixtures_test_blocked);
    lib_console_release(lib_console_broker_test_broker.current.console);
    lib_fixtures_test_tracked_destroy(&lib_console_broker_test_mutex, gate);
    lib_fixtures_test_tracked_destroy(&lib_console_broker_test_mutex, lib_console_broker_test_broker.transaction_lock);
    lib_test_assert(lib_console_broker_test_mutex.live == 0);
    return 0;
}
