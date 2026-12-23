#ifndef LIB_TEST_BLOCKING_GATE_H
#define LIB_TEST_BLOCKING_GATE_H

#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/base/sync_interface.h"

static lib_win32_handle blocked;
static base_sync_mutex *expected_gate;
static lib_win32_long contender;
static lib_u32 mutex_creates, fail_mutex, live_mutexes;
static lib_status tracked_create(base_sync_mutex **out)
{
    if (++mutex_creates == fail_mutex) {
        *out = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    lib_status status = base_sync_mutex_create(out);
    if (status == LIB_STATUS_OK) ++live_mutexes;
    return status;
}
static void tracked_destroy(base_sync_mutex *mutex)
{
    if (mutex != LIB_NULL) { lib_test_assert(live_mutexes); --live_mutexes; }
    base_sync_mutex_destroy(mutex);
}
static void tracked_enter(base_sync_mutex *mutex)
{
    if (lib_win32_get_current_thread_id() == (lib_win32_dword)lib_win32_interlocked_compare_exchange(&contender, 0, 0)) {
        if (expected_gate != LIB_NULL) {
            lib_test_assert(mutex == expected_gate);
            expected_gate = LIB_NULL;
        }
        lib_win32_set_event(blocked); /* The contender has reached the owner-held lock. */
    }
    base_sync_mutex_lock(mutex);
}

#endif
