#ifndef LIB_FIXTURES_TEST_BLOCKING_GATE_INTERFACE_H
#define LIB_FIXTURES_TEST_BLOCKING_GATE_INTERFACE_H

#include "lib/types/test_interface.h"
#include "lib/base/sync_interface.h"

static lib_base_sync_event *lib_fixtures_test_blocked;
static lib_base_sync_mutex *lib_fixtures_test_expected_gate;
static lib_u32 lib_fixtures_test_mutex_creates, lib_fixtures_test_fail_mutex, lib_fixtures_test_live_mutexes;
static lib_status lib_fixtures_test_tracked_create(lib_base_sync_mutex **out_mutex)
{
    if (++lib_fixtures_test_mutex_creates == lib_fixtures_test_fail_mutex) {
        *out_mutex = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    lib_status status = lib_base_sync_mutex_create(out_mutex);
    if (status == LIB_STATUS_OK) ++lib_fixtures_test_live_mutexes;
    return status;
}
static void lib_fixtures_test_tracked_destroy(lib_base_sync_mutex *mutex)
{
    if (mutex != LIB_NULL) { lib_test_assert(lib_fixtures_test_live_mutexes); --lib_fixtures_test_live_mutexes; }
    lib_base_sync_mutex_destroy(mutex);
}
static void lib_fixtures_test_tracked_enter(lib_base_sync_mutex *mutex)
{
    if (lib_fixtures_test_expected_gate != LIB_NULL) {
        lib_test_assert(mutex == lib_fixtures_test_expected_gate);
        lib_fixtures_test_expected_gate = LIB_NULL;
        lib_test_assert(lib_base_sync_event_signal(lib_fixtures_test_blocked) == LIB_STATUS_OK);
    }
    lib_base_sync_mutex_lock(mutex);
}

#endif
