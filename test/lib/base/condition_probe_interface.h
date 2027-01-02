#ifndef LIB_BASE_TEST_CONDITION_PROBE_H
#define LIB_BASE_TEST_CONDITION_PROBE_H

#include "lib/base/sync_interface.h"
#include "lib/types/test_interface.h"

static lib_bool lib_base_test_fail_mutex, lib_base_test_fail_condition, lib_base_test_fail_wait;
static lib_u32 lib_base_test_mutexes, lib_base_test_conditions;

static lib_status lib_base_test_create_mutex(lib_base_sync_mutex **out_mutex)
{
    if (lib_base_test_fail_mutex) { *out_mutex = LIB_NULL; return LIB_STATUS_NO_MEMORY; }
    lib_status status = lib_base_sync_mutex_create(out_mutex);
    if (status == LIB_STATUS_OK) ++lib_base_test_mutexes;
    return status;
}
static void lib_base_test_destroy_mutex(lib_base_sync_mutex *p)
{
    if (p != LIB_NULL) { lib_test_assert(lib_base_test_mutexes != 0u); --lib_base_test_mutexes; }
    lib_base_sync_mutex_destroy(p);
}
static lib_status lib_base_test_create_condition(lib_base_sync_condition **out_condition)
{
    if (lib_base_test_fail_condition) { *out_condition = LIB_NULL; return LIB_STATUS_NO_MEMORY; }
    lib_status status = lib_base_sync_condition_create(out_condition);
    if (status == LIB_STATUS_OK) ++lib_base_test_conditions;
    return status;
}
static void lib_base_test_destroy_condition(lib_base_sync_condition *p)
{
    if (p != LIB_NULL) { lib_test_assert(lib_base_test_conditions != 0u); --lib_base_test_conditions; }
    lib_base_sync_condition_destroy(p);
}
static lib_base_sync_event *lib_base_test_waiting;
static lib_bool lib_base_test_wait(lib_base_sync_condition *condition, lib_base_sync_mutex *mutex)
{
    if (lib_base_test_fail_wait) { lib_base_test_fail_wait = 0; return LIB_FALSE; }
    lib_test_assert(lib_base_test_waiting != LIB_NULL);
    lib_test_assert(lib_base_sync_event_signal(lib_base_test_waiting) == LIB_STATUS_OK);
    return lib_base_sync_condition_wait(condition, mutex);
}
#define lib_base_sync_mutex_create lib_base_test_create_mutex
#define lib_base_sync_mutex_destroy lib_base_test_destroy_mutex
#define lib_base_sync_condition_create lib_base_test_create_condition
#define lib_base_sync_condition_destroy lib_base_test_destroy_condition
#define lib_base_sync_condition_wait lib_base_test_wait

#endif
