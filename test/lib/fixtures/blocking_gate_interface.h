#ifndef LIB_FIXTURES_TEST_BLOCKING_GATE_INTERFACE_H
#define LIB_FIXTURES_TEST_BLOCKING_GATE_INTERFACE_H

#include "lib/types/test_interface.h"
#include "lib/base/sync_interface.h"

static lib_base_sync_event *lib_fixtures_test_blocked;
static lib_base_sync_mutex *lib_fixtures_test_expected_gate;
typedef struct lib_fixtures_test_mutex_probe {
    lib_u32 creates, fail_at, live;
} lib_fixtures_test_mutex_probe;
static lib_status lib_fixtures_test_tracked_create(lib_fixtures_test_mutex_probe *probe, lib_base_sync_mutex **out_mutex)
{
    if (++probe->creates == probe->fail_at) {
        *out_mutex = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    lib_status status = lib_base_sync_mutex_create(out_mutex);
    if (status == LIB_STATUS_OK) ++probe->live;
    return status;
}
static void lib_fixtures_test_tracked_destroy(lib_fixtures_test_mutex_probe *probe, lib_base_sync_mutex *mutex)
{
    if (mutex != LIB_NULL) { lib_test_assert(probe->live); --probe->live; }
    lib_base_sync_mutex_destroy(mutex);
}
static inline void lib_fixtures_test_tracked_enter(lib_base_sync_mutex *mutex)
{
    if (lib_fixtures_test_expected_gate != LIB_NULL) {
        lib_test_assert(mutex == lib_fixtures_test_expected_gate);
        lib_fixtures_test_expected_gate = LIB_NULL;
        lib_test_assert(lib_base_sync_event_signal(lib_fixtures_test_blocked) == LIB_STATUS_OK);
    }
    lib_base_sync_mutex_lock(mutex);
}

#endif
