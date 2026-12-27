#include "lib/types/test_interface.h"
#include "lib/base/sync_interface.h"

static void lib_base_test_wait_for_cancel(void *context, const lib_base_sync_task *task)
{
    (void)context;
    lib_test_assert(lib_base_sync_wait_any(LIB_NULL, 0u, task, LIB_UINT32_MAX, LIB_NULL) ==
        LIB_BASE_SYNC_WAIT_CANCELLED);
}

int main(void)
{
    lib_base_sync_event *event, *events[64] = { LIB_NULL };
    lib_base_sync_task *task;
    lib_u32 index;
    lib_test_assert(lib_base_sync_task_create(lib_base_test_wait_for_cancel, LIB_NULL, &task) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &events[0]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &events[1]) == LIB_STATUS_OK);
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

    for (lib_u32 i = 2; i < 64; ++i)
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &events[i]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_signal(events[62]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_wait_any(events, 64, LIB_NULL, 0, &index) == LIB_BASE_SYNC_WAIT_INVALID_ARGUMENT);
    lib_test_assert(lib_base_sync_wait_any(events, 63, task, 0, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 62);

    lib_test_assert(lib_base_sync_event_signal(events[1]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_signal(events[0]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_wait_any(events, 2, task, 0, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 0);
    lib_test_assert(lib_base_sync_wait_any(events, 2, task, 0, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 1);
    lib_test_assert(lib_base_sync_event_signal(events[0]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_request_cancel(task) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_wait_any(events, 2, task, 0, &index) == LIB_BASE_SYNC_WAIT_CANCELLED);
    lib_test_assert(index == LIB_UINT32_MAX);
    lib_test_assert(lib_base_sync_event_wait(events[0], 0) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_wait(events[0], 0) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_test_assert(lib_base_sync_task_cancelled(task));
    lib_test_assert(lib_base_sync_task_destroy(task) == LIB_STATUS_OK);
    for (lib_u32 i = 0; i < 64; ++i) lib_base_sync_event_destroy(events[i]);
    return 0;
}
