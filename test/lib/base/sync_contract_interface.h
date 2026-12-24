#ifndef LIB_BASE_TEST_SYNC_CONTRACT_INTERFACE_H
#define LIB_BASE_TEST_SYNC_CONTRACT_INTERFACE_H

#include "lib/types/test_interface.h"
#include "lib/base/sync_interface.h"

static void lib_base_test_check_sync_contract(lib_base_sync_task *task, lib_base_sync_event *first, lib_base_sync_event *second)
{
    lib_base_sync_event *event, *events[] = { first, second, LIB_NULL };
    lib_u32 index;
    lib_test_assert(lib_base_sync_task_destroy(LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_join(LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_request_cancel(LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_wait_any(LIB_NULL, 1, task, 0, &index) == LIB_BASE_SYNC_WAIT_INVALID_ARGUMENT);
    lib_test_assert(lib_base_sync_wait_any(LIB_NULL, 0u, LIB_NULL, 0, LIB_NULL) == LIB_BASE_SYNC_WAIT_INVALID_ARGUMENT);
    lib_test_assert(!lib_base_sync_task_cancelled(LIB_NULL) && !lib_base_sync_task_cancelled(task));
    lib_test_assert(lib_base_sync_wait_any(events, 3, task, 0, &index) == LIB_BASE_SYNC_WAIT_INVALID_ARGUMENT);
    event = (void *)1;
    lib_test_assert(lib_base_sync_event_create((lib_base_sync_event_mode)99, &event) ==
        LIB_STATUS_INVALID_ARGUMENT && event == LIB_NULL);
    lib_test_assert(lib_base_sync_event_wait(LIB_NULL, 0) == LIB_BASE_SYNC_WAIT_INVALID_ARGUMENT);
}

static void lib_base_test_check_cancel_priority(lib_base_sync_task *task, lib_base_sync_event **events)
{
    lib_u32 index = 0;
    lib_test_assert(lib_base_sync_event_signal(events[0]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_request_cancel(task) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_wait_any(events, 2, task, 0, &index) == LIB_BASE_SYNC_WAIT_CANCELLED);
    lib_test_assert(index == LIB_UINT32_MAX);
    lib_test_assert(lib_base_sync_event_wait(events[0], 0) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_wait(events[0], 0) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_test_assert(lib_base_sync_task_cancelled(task));
}

#endif
