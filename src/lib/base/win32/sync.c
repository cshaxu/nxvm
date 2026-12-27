#include "lib/types/memory_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/base/sync.h"

#include "lib/types/os_sync_interface.h"

struct lib_base_sync_event { lib_win32_handle handle; };
struct lib_base_sync_mutex { lib_win32_critical_section gate; };

lib_status lib_base_sync_mutex_create(lib_base_sync_mutex **out_mutex)
{
    lib_base_sync_mutex *mutex;
    *out_mutex = LIB_NULL;
    mutex = lib_allocate(sizeof(*mutex));
    if (mutex == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    if (!lib_win32_initialize_critical_section_and_spin_count(&mutex->gate, 0u)) {
        lib_release(mutex);
        return LIB_STATUS_IO_ERROR;
    }
    *out_mutex = mutex;
    return LIB_STATUS_OK;
}

void lib_base_sync_mutex_destroy(lib_base_sync_mutex *mutex)
{
    if (mutex == LIB_NULL) return;
    lib_win32_delete_critical_section(&mutex->gate);
    lib_release(mutex);
}

void lib_base_sync_mutex_lock(lib_base_sync_mutex *mutex)
{ lib_win32_enter_critical_section(&mutex->gate); }
void lib_base_sync_mutex_unlock(lib_base_sync_mutex *mutex)
{ lib_win32_leave_critical_section(&mutex->gate); }

struct lib_base_sync_condition { lib_win32_condition_variable native; };

lib_status lib_base_sync_condition_create(lib_base_sync_condition **out_condition)
{
    lib_base_sync_condition *condition = lib_allocate(sizeof(*condition));
    *out_condition = condition;
    if (condition == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    lib_win32_initialize_condition_variable(&condition->native);
    return LIB_STATUS_OK;
}

void lib_base_sync_condition_destroy(lib_base_sync_condition *condition)
{ lib_release(condition); }

lib_bool lib_base_sync_condition_wait(lib_base_sync_condition *condition,
    lib_base_sync_mutex *mutex)
{
    return lib_win32_sleep_condition_variable_cs(&condition->native,
        &mutex->gate, LIB_WIN32_INFINITE) != 0;
}

void lib_base_sync_condition_notify(lib_base_sync_condition *condition)
{ lib_win32_wake_condition_variable(&condition->native); }

struct lib_base_win32_sync_task {
    lib_base_sync_task task;
    lib_win32_handle thread;
};

static lib_win32_dword LIB_WIN32_WINAPI lib_base_win32_sync_main(lib_win32_lpvoid opaque)
{
    struct lib_base_win32_sync_task *state = opaque;
    state->task.entry(state->task.context, &state->task);
    return 0u;
}

void lib_base_sync_sleep_milliseconds(lib_u32 milliseconds)
{ lib_win32_sleep((lib_win32_dword)milliseconds); }
void lib_base_sync_yield(void) { lib_win32_sleep(0u); }

lib_status lib_base_sync_platform_event_create(lib_bool manual_reset,
    lib_base_sync_event **out_event)
{
    lib_base_sync_event *event;
    event = lib_allocate_zero(1u, sizeof(*event));
    if (event == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    event->handle = lib_win32_create_event_a(LIB_NULL, manual_reset, LIB_WIN32_FALSE, LIB_NULL);
    if (event->handle == LIB_NULL) { lib_release(event); return LIB_STATUS_IO_ERROR; }
    *out_event = event;
    return LIB_STATUS_OK;
}

void lib_base_sync_event_destroy(lib_base_sync_event *event)
{
    if (event == LIB_NULL) return;
    (void)lib_win32_close_handle(event->handle);
    lib_release(event);
}
lib_status lib_base_sync_event_signal(lib_base_sync_event *event)
{ return lib_win32_set_event(event->handle) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR; }
lib_status lib_base_sync_event_reset(lib_base_sync_event *event)
{ return lib_win32_reset_event(event->handle) ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR; }

lib_base_sync_wait_result lib_base_sync_platform_event_wait_many(
    lib_base_sync_event *const *events, lib_u32 event_count,
    lib_u32 timeout_milliseconds, lib_u32 *out_event_index)
{
    lib_win32_handle handles[LIB_WIN32_MAXIMUM_WAIT_OBJECTS];
    lib_win32_dword result;
    lib_u32 index;
    index = 0u;
    do {
        handles[index] = events[index]->handle;
    } while (++index < event_count);
    result = lib_win32_wait_for_multiple_objects((lib_win32_dword)event_count, handles, LIB_WIN32_FALSE,
        (lib_win32_dword)timeout_milliseconds);
    if (result < LIB_WIN32_WAIT_OBJECT_0 + event_count) {
        *out_event_index = result - LIB_WIN32_WAIT_OBJECT_0;
        return LIB_BASE_SYNC_WAIT_SIGNALED;
    }
    return result == LIB_WIN32_WAIT_TIMEOUT ? LIB_BASE_SYNC_WAIT_TIMED_OUT : LIB_BASE_SYNC_WAIT_FAULT;
}

lib_status lib_base_sync_platform_task_create(lib_base_sync_task_entry entry,
    void *context, lib_base_sync_event *cancellation, lib_base_sync_task **out_task)
{
    struct lib_base_win32_sync_task *task;
    task = lib_allocate_zero(1u, sizeof(*task));
    if (task == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    task->task.entry = entry; task->task.context = context;
    task->task.cancellation = cancellation;
    task->thread = lib_win32_create_thread(LIB_NULL, 0u, lib_base_win32_sync_main, task, 0u, LIB_NULL);
    if (task->thread == LIB_NULL) { lib_release(task); return LIB_STATUS_IO_ERROR; }
    *out_task = &task->task;
    return LIB_STATUS_OK;
}

lib_status lib_base_sync_platform_task_join(lib_base_sync_task *task, lib_bool wait)
{
    struct lib_base_win32_sync_task *state = (struct lib_base_win32_sync_task *)task;
    return lib_win32_wait_for_single_object(state->thread, wait ? LIB_WIN32_INFINITE : 0u) ==
        LIB_WIN32_WAIT_OBJECT_0 ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}
lib_status lib_base_sync_platform_task_destroy(lib_base_sync_task *task)
{
    struct lib_base_win32_sync_task *state = (struct lib_base_win32_sync_task *)task;
    lib_bool closed = lib_win32_close_handle(state->thread);
    lib_release(state);
    return closed ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}
