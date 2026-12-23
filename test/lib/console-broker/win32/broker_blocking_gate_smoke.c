#include "../../fixtures/blocking_gate_interface.h"

#define base_sync_mutex_lock tracked_enter
#define base_sync_mutex_create tracked_create
#define base_sync_mutex_destroy tracked_destroy
#include "lib/console-broker/win32/output.c"
#include "lib/console-broker/win32/console.c"
#include "lib/console-broker/console.c"
#undef base_sync_mutex_lock
#undef base_sync_mutex_create
#undef base_sync_mutex_destroy

static console_broker_backend backend;
static console_broker broker;
static lib_i32 mode;
static lib_win32_dword LIB_WIN32_WINAPI lock_consumer(void *unused)
{
    (void)unused;
    lib_win32_interlocked_exchange(&contender, (lib_win32_long)lib_win32_get_current_thread_id());
    if (mode == 1) {
        console_broker_backend_lock_output(&backend);
        console_broker_backend_unlock_output(&backend);
    } else {
        lib_test_assert(console_broker_request_cooked_line(&broker, broker.current.console) == LIB_STATUS_INVALID_STATE);
    }
    return 0;
}
int main(void)
{
    lib_test_assert(lib_console_create(&broker.current.console) == LIB_STATUS_OK);
    lib_test_assert(tracked_create(&backend.output_lock) == LIB_STATUS_OK);
    lib_test_assert(tracked_create(&broker.transaction_lock) == LIB_STATUS_OK);
    for (mode = 1; mode < 3; ++mode) {
        base_sync_mutex *held = mode == 1 ? backend.output_lock : broker.transaction_lock;
        blocked = lib_win32_create_event_a(LIB_NULL, LIB_WIN32_TRUE, LIB_WIN32_FALSE, LIB_NULL);
        lib_test_assert(blocked);
        expected_gate = held;
        base_sync_mutex_lock(held);
        lib_win32_handle thread = lib_win32_create_thread(LIB_NULL, 0, lock_consumer, LIB_NULL, 0, LIB_NULL);
        lib_test_assert(thread && lib_win32_wait_for_single_object(blocked, 5000) == LIB_WIN32_WAIT_OBJECT_0);
        lib_test_assert(lib_win32_wait_for_single_object(thread, 0) == LIB_WIN32_WAIT_TIMEOUT);
        base_sync_mutex_unlock(held);
        lib_test_assert(lib_win32_wait_for_single_object(thread, 5000) == LIB_WIN32_WAIT_OBJECT_0);
        lib_win32_interlocked_exchange(&contender, 0);
        lib_win32_close_handle(thread); lib_win32_close_handle(blocked);
    }
    lib_console_release(broker.current.console);
    tracked_destroy(backend.output_lock);
    tracked_destroy(broker.transaction_lock);
    lib_test_assert(live_mutexes == 0);
    return 0;
}
