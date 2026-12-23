#ifndef BASE_TEST_SYNC_CONTRACT_INTERFACE_H
#define BASE_TEST_SYNC_CONTRACT_INTERFACE_H

#include "lib/types/test_interface.h"
#include "lib/base/sync_interface.h"

static void check_sync_contract(base_sync_task *task, base_sync_event *first, base_sync_event *second)
{
    base_sync_event *event, *events[] = { first, second, LIB_NULL };
    lib_u32 index;
    lib_test_assert(base_sync_task_destroy(LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_join(LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(base_sync_task_request_cancel(LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(base_sync_wait_any(LIB_NULL, 1, task, 0, &index) == BASE_SYNC_WAIT_INVALID_ARGUMENT);
    lib_test_assert(base_sync_wait_any(LIB_NULL, 0u, LIB_NULL, 0, LIB_NULL) == BASE_SYNC_WAIT_INVALID_ARGUMENT);
    lib_test_assert(!base_sync_task_cancelled(LIB_NULL) && !base_sync_task_cancelled(task));
    lib_test_assert(base_sync_wait_any(events, 3, task, 0, &index) == BASE_SYNC_WAIT_INVALID_ARGUMENT);
    event = (void *)1;
    lib_test_assert(base_sync_event_create((base_sync_event_mode)99, &event) ==
        LIB_STATUS_INVALID_ARGUMENT && event == LIB_NULL);
    lib_test_assert(base_sync_event_wait(LIB_NULL, 0) == BASE_SYNC_WAIT_INVALID_ARGUMENT);
}

#endif
