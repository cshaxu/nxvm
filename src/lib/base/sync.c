#include "lib/base/sync.h"

lib_status lib_base_sync_event_create(lib_base_sync_event_mode mode,
    lib_base_sync_event **out_event)
{
    *out_event = LIB_NULL;
    if (mode != LIB_BASE_SYNC_EVENT_MANUAL_RESET && mode != LIB_BASE_SYNC_EVENT_AUTO_RESET)
        return LIB_STATUS_INVALID_ARGUMENT;
    return lib_base_sync_platform_event_create(mode == LIB_BASE_SYNC_EVENT_MANUAL_RESET,
        out_event);
}

lib_base_sync_wait_result lib_base_sync_wait_any(lib_base_sync_event *const *events,
    lib_u32 event_count, const lib_base_sync_task *cancel_task,
    lib_u32 timeout_milliseconds, lib_u32 *out_event_index)
{
    lib_base_sync_event *platform_events[64];
    lib_u32 event_count_with_cancel = 0u;
    lib_u32 signaled_index = 0u;
    lib_u32 index;
    lib_base_sync_wait_result result;

    if ((event_count != 0u && events == LIB_NULL) ||
        (event_count == 0u && cancel_task == LIB_NULL) || event_count > 63u)
        return LIB_BASE_SYNC_WAIT_INVALID_ARGUMENT;
    if (out_event_index != LIB_NULL) *out_event_index = LIB_UINT32_MAX;
    if (cancel_task != LIB_NULL)
        platform_events[event_count_with_cancel++] = cancel_task->cancellation;
    for (index = 0u; index < event_count; ++index) {
        if (events[index] == LIB_NULL)
            return LIB_BASE_SYNC_WAIT_INVALID_ARGUMENT;
        platform_events[event_count_with_cancel++] = events[index];
    }
    result = lib_base_sync_platform_event_wait_many(platform_events, event_count_with_cancel,
        timeout_milliseconds, &signaled_index);
    if (result != LIB_BASE_SYNC_WAIT_SIGNALED) return result;
    if (cancel_task != LIB_NULL && signaled_index == 0u)
        return LIB_BASE_SYNC_WAIT_CANCELLED;
    if (out_event_index != LIB_NULL)
        *out_event_index = signaled_index - (cancel_task != LIB_NULL ? 1u : 0u);
    return LIB_BASE_SYNC_WAIT_SIGNALED;
}

lib_base_sync_wait_result lib_base_sync_event_wait(lib_base_sync_event *event,
    lib_u32 timeout_milliseconds)
{
    return lib_base_sync_wait_any(&event, 1u, LIB_NULL, timeout_milliseconds,
        LIB_NULL);
}

lib_status lib_base_sync_task_create(lib_base_sync_task_entry entry, void *context,
    lib_base_sync_task **out_task)
{
    lib_base_sync_event *cancellation;
    lib_status status;

    *out_task = LIB_NULL;
    status = lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &cancellation);
    if (status != LIB_STATUS_OK) return status;
    status = lib_base_sync_platform_task_create(entry, context, cancellation, out_task);
    if (status != LIB_STATUS_OK) lib_base_sync_event_destroy(cancellation);
    return status;
}

lib_status lib_base_sync_task_request_cancel(lib_base_sync_task *task)
{
    return task == LIB_NULL ? LIB_STATUS_OK :
        lib_base_sync_event_signal(task->cancellation);
}

lib_bool lib_base_sync_task_cancelled(const lib_base_sync_task *task)
{
    return lib_base_sync_wait_any(LIB_NULL, 0u, task, 0u, LIB_NULL) == LIB_BASE_SYNC_WAIT_CANCELLED;
}

lib_status lib_base_sync_task_join(lib_base_sync_task *task)
{
    return task == LIB_NULL ? LIB_STATUS_OK : lib_base_sync_platform_task_join(task, LIB_TRUE);
}

lib_status lib_base_sync_task_reap(lib_base_sync_task *task, lib_bool wait)
{
    if (lib_base_sync_platform_task_join(task, wait) != LIB_STATUS_OK)
        return LIB_STATUS_INTERNAL_ERROR;
    lib_base_sync_event_destroy(task->cancellation);
    return lib_base_sync_platform_task_destroy(task);
}

lib_status lib_base_sync_task_destroy(lib_base_sync_task *task)
{
    lib_status status;
    if (task == LIB_NULL) return LIB_STATUS_OK;
    status = lib_base_sync_event_signal(task->cancellation);
    if (status != LIB_STATUS_OK) return status;
    status = lib_base_sync_task_reap(task, LIB_TRUE);
    return status == LIB_STATUS_INTERNAL_ERROR ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}
