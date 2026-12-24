#ifndef LIB_TEST_BLOCKING_GATE_H
#define LIB_TEST_BLOCKING_GATE_H

#include "lib/types/test_interface.h"
#include "lib/base/sync_interface.h"

static base_sync_event *blocked;
static base_sync_mutex *expected_gate;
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
    if (expected_gate != LIB_NULL) {
        lib_test_assert(mutex == expected_gate);
        expected_gate = LIB_NULL;
        lib_test_assert(base_sync_event_signal(blocked) == LIB_STATUS_OK);
    }
    base_sync_mutex_lock(mutex);
}

#endif
