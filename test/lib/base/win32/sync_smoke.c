#include "lib/types/test_interface.h"
#include "lib/types/os_scalar_interface.h"
#include "lib/types/os_window_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/os_sync_interface.h"
#include "lib/base/sync_interface.h"

static lib_u32 lib_base_win32_test_allocations, lib_base_win32_test_releases, lib_base_win32_test_joins, lib_base_win32_test_allocation_attempts, lib_base_win32_test_fail_allocation;
static lib_i32 lib_base_win32_test_fail_create, lib_base_win32_test_fail_signal, lib_base_win32_test_fail_reset, lib_base_win32_test_fail_thread, lib_base_win32_test_fail_join;
static lib_win32_handle lib_base_win32_test_fail_close;
static lib_win32_dword lib_base_win32_test_join_timeout;
static lib_iptr lib_base_win32_test_observed_identity;
static lib_win32_handle LIB_WIN32_WINAPI lib_base_win32_test_create_event(lib_win32_lpsecurity_attributes attributes, lib_win32_bool manual,
    lib_win32_bool initial, lib_win32_lpcstr name)
{ return lib_base_win32_test_fail_create ? LIB_NULL : lib_win32_create_event_a(attributes, manual, initial, name); }
static lib_win32_bool LIB_WIN32_WINAPI lib_base_win32_test_signal_event(lib_win32_handle handle)
{ return lib_base_win32_test_fail_signal ? LIB_WIN32_FALSE : lib_win32_set_event(handle); }
static lib_win32_bool LIB_WIN32_WINAPI lib_base_win32_test_reset_event(lib_win32_handle handle)
{ return lib_base_win32_test_fail_reset ? LIB_WIN32_FALSE : lib_win32_reset_event(handle); }
static void *lib_base_win32_test_allocate(lib_size count, lib_size size)
{
    if (++lib_base_win32_test_allocation_attempts == lib_base_win32_test_fail_allocation) return LIB_NULL;
    ++lib_base_win32_test_allocations; return lib_allocate_zero(count, size);
}
static void lib_base_win32_test_release(void *memory)
{ if (memory) ++lib_base_win32_test_releases; lib_release(memory); }
static lib_win32_dword LIB_WIN32_WINAPI lib_base_win32_test_join_wait(lib_win32_handle handle, lib_win32_dword timeout)
{
    ++lib_base_win32_test_joins;
    lib_base_win32_test_join_timeout = timeout;
    return lib_base_win32_test_fail_join ? LIB_WIN32_WAIT_FAILED : lib_win32_wait_for_single_object(handle, timeout);
}
static lib_win32_bool LIB_WIN32_WINAPI lib_base_win32_test_close_handle(lib_win32_handle handle)
{ return lib_win32_close_handle(handle) && handle != lib_base_win32_test_fail_close; }
#undef lib_win32_close_handle
#define lib_win32_close_handle lib_base_win32_test_close_handle
static lib_win32_handle LIB_WIN32_WINAPI lib_base_win32_test_create_thread(lib_win32_lpsecurity_attributes a, lib_win32_size_t size,
    lib_win32_thread_start_routine entry, lib_win32_lpvoid context, lib_win32_dword flags, lib_win32_lpdword id)
{ return lib_base_win32_test_fail_thread ? LIB_NULL : lib_win32_create_thread(a, size, entry, context, flags, id); }
#undef lib_allocate_zero
#undef lib_release
#undef lib_win32_wait_for_single_object
#define lib_allocate_zero lib_base_win32_test_allocate
#define lib_release lib_base_win32_test_release
#define lib_win32_wait_for_single_object lib_base_win32_test_join_wait
#undef lib_win32_create_event_a
#undef lib_win32_set_event
#undef lib_win32_reset_event
#define lib_win32_create_event_a lib_base_win32_test_create_event
#define lib_win32_set_event lib_base_win32_test_signal_event
#define lib_win32_reset_event lib_base_win32_test_reset_event
#undef lib_win32_create_thread
#define lib_win32_create_thread lib_base_win32_test_create_thread
#include "lib/base/win32/sync.c"
#include "lib/base/sync.c"
#include "../sync_contract_interface.h"

static void lib_base_win32_test_task_entry(void *context, const lib_base_sync_task *task)
{
    lib_u32 *completed = context;
    lib_base_win32_test_observed_identity = (lib_iptr)task;
    lib_test_assert(lib_base_sync_wait_any(LIB_NULL, 0u, task, LIB_UINT32_MAX, LIB_NULL) == LIB_BASE_SYNC_WAIT_CANCELLED);
    *completed = 1;
}
static void lib_base_win32_test_immediate_entry(void *context, const lib_base_sync_task *task)
{
    lib_base_win32_test_observed_identity = (lib_iptr)task;
    *(lib_u32 *)context = 2;
}

int main(void)
{
    lib_base_sync_mutex_destroy(LIB_NULL);
    lib_base_sync_event *event;
    lib_base_sync_task *task;
    lib_iptr identity;
    lib_u32 completed = 0;
    lib_base_sync_event_destroy(LIB_NULL);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &event) == LIB_STATUS_OK);
    lib_test_assert(lib_base_win32_test_allocations == 1);
    lib_test_assert(lib_base_sync_event_signal(event) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(event, 0) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_wait(event, 0) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_reset(event) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(event, 0) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_base_sync_event_destroy(event);
    lib_test_assert(lib_base_win32_test_releases == 1);
    lib_test_assert(lib_base_sync_task_create(lib_base_win32_test_task_entry, &completed, &task) == LIB_STATUS_OK);
    lib_test_assert(lib_base_win32_test_allocations == 3); /* cancellation event + thread, no startup allocation */
    identity = (lib_iptr)task;
    lib_test_assert(lib_base_sync_task_destroy(task) == LIB_STATUS_OK);
    lib_test_assert(lib_base_win32_test_observed_identity == identity && completed && lib_base_win32_test_joins == 1 && lib_base_win32_test_allocations == lib_base_win32_test_releases);
    /* Count both common and platform allocation sites, including failed create. */
    for (lib_u32 failure = 1; failure <= 2; ++failure) {
        lib_base_win32_test_fail_allocation = lib_base_win32_test_allocation_attempts + failure;
        task = (void *)1;
        lib_test_assert(lib_base_sync_task_create(lib_base_win32_test_task_entry, &completed, &task) == LIB_STATUS_NO_MEMORY);
        lib_test_assert(task == LIB_NULL && lib_base_win32_test_allocations == lib_base_win32_test_releases);
    }
    lib_base_win32_test_fail_allocation = 0;
    lib_base_win32_test_fail_thread = 1;
    lib_test_assert(lib_base_sync_task_create(lib_base_win32_test_task_entry, &completed, &task) == LIB_STATUS_IO_ERROR);
    lib_test_assert(task == LIB_NULL && lib_base_win32_test_allocations == lib_base_win32_test_releases && lib_base_win32_test_joins == 1);
    lib_base_win32_test_fail_thread = 0; lib_base_win32_test_fail_create = 1;
    lib_test_assert(lib_base_sync_task_create(lib_base_win32_test_task_entry, &completed, &task) == LIB_STATUS_IO_ERROR);
    lib_test_assert(task == LIB_NULL && lib_base_win32_test_allocations == lib_base_win32_test_releases);
    lib_base_win32_test_fail_create = 0;
    lib_test_assert(lib_base_sync_task_create(lib_base_win32_test_immediate_entry, &completed, &task) == LIB_STATUS_OK);
    identity = (lib_iptr)task;
    lib_base_sync_event *events[64] = { LIB_NULL };
    lib_u32 index;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &events[0]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &events[1]) == LIB_STATUS_OK);
    lib_base_test_check_sync_contract(task, events[0], events[1]);
    for (lib_u32 i = 2; i < 64; ++i)
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &events[i]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_signal(events[62]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_wait_any(events, 64, LIB_NULL, 0, &index) == LIB_BASE_SYNC_WAIT_INVALID_ARGUMENT);
    lib_test_assert(lib_base_sync_wait_any(events, 63, task, 0, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 62);
    lib_test_assert(lib_base_sync_event_signal(events[1]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_signal(events[0]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_wait_any(events, 2, task, 0, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 0);
    lib_test_assert(lib_base_sync_wait_any(events, 2, task, 0, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 1);
    lib_base_test_check_cancel_priority(task, events);
    for (lib_u32 i = 0; i < 64; ++i) lib_base_sync_event_destroy(events[i]);
    lib_test_assert(lib_base_sync_task_destroy(task) == LIB_STATUS_OK);
    lib_test_assert(lib_base_win32_test_observed_identity == identity && completed == 2 && lib_base_win32_test_joins == 2 && lib_base_win32_test_allocations == lib_base_win32_test_releases);
    lib_test_assert(lib_base_sync_task_create(lib_base_win32_test_task_entry, &completed, &task) == LIB_STATUS_OK);
    {
        lib_u32 before = lib_base_win32_test_releases;
        lib_base_win32_test_fail_signal = 1;
        lib_test_assert(lib_base_sync_task_destroy(task) == LIB_STATUS_IO_ERROR);
        lib_test_assert(lib_base_win32_test_releases == before && lib_base_win32_test_joins == 2);
        lib_base_win32_test_fail_signal = 0; lib_base_win32_test_fail_join = 1;
        lib_test_assert(lib_base_sync_task_destroy(task) == LIB_STATUS_IO_ERROR);
        lib_test_assert(lib_base_win32_test_releases == before && lib_base_win32_test_joins == 3);
        lib_test_assert(task->cancellation != LIB_NULL); /* No reference has been disposed. */
        lib_base_win32_test_fail_join = 0;
        lib_test_assert(lib_base_sync_task_destroy(task) == LIB_STATUS_OK);
        lib_test_assert(lib_base_win32_test_allocations == lib_base_win32_test_releases && lib_base_win32_test_joins == 4);
    }
    /* Cancellation failure permits only a nonblocking exit check. Once
     * joined, even a reported close failure consumes the owned task. */
    lib_test_assert(lib_base_sync_task_create(lib_base_win32_test_task_entry, &completed, &task) == LIB_STATUS_OK);
    lib_base_win32_test_fail_signal = 1;
    lib_test_assert(lib_base_sync_task_request_cancel(task) == LIB_STATUS_IO_ERROR);
    lib_base_win32_test_fail_signal = 0;
    lib_test_assert(lib_base_sync_task_reap(task, LIB_FALSE) == LIB_STATUS_INTERNAL_ERROR);
    lib_test_assert(lib_base_win32_test_join_timeout == 0u && lib_base_win32_test_releases + 2u == lib_base_win32_test_allocations);
    lib_test_assert(lib_base_sync_task_request_cancel(task) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_join(task) == LIB_STATUS_OK && lib_base_win32_test_join_timeout == LIB_WIN32_INFINITE);
    lib_base_win32_test_fail_close = ((struct lib_base_win32_sync_task *)task)->thread;
    lib_test_assert(lib_base_sync_task_reap(task, LIB_FALSE) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_base_win32_test_join_timeout == 0u && lib_base_win32_test_allocations == lib_base_win32_test_releases);
    /* Destroy callers retain the task on every failure. A consumed
     * task must never be offered for retry after a close error. */
    lib_test_assert(lib_base_sync_task_create(lib_base_win32_test_task_entry, &completed, &task) == LIB_STATUS_OK);
    lib_base_win32_test_fail_close = ((struct lib_base_win32_sync_task *)task)->thread;
    lib_test_assert(lib_base_sync_task_destroy(task) == LIB_STATUS_OK);
    lib_test_assert(lib_base_win32_test_join_timeout == LIB_WIN32_INFINITE && lib_base_win32_test_allocations == lib_base_win32_test_releases);
    lib_base_win32_test_fail_close = LIB_NULL;
    event = (void *)1;
    lib_base_win32_test_fail_create = 1;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &event) ==
        LIB_STATUS_IO_ERROR && event == LIB_NULL);
    lib_base_win32_test_fail_create = 0;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &event) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_signal(event) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_signal(event) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(event, 0) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_wait_any(&event, 1, LIB_NULL, 0, &index) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_test_assert(index == LIB_UINT32_MAX);
    lib_base_win32_test_fail_signal = lib_base_win32_test_fail_reset = 1;
    lib_test_assert(lib_base_sync_event_signal(event) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_base_sync_event_reset(event) == LIB_STATUS_IO_ERROR);
    lib_base_win32_test_fail_signal = lib_base_win32_test_fail_reset = 0;
    lib_test_assert(lib_base_sync_event_signal(event) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_reset(event) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(event, 0) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_base_sync_event_destroy(event);
    lib_test_assert(lib_base_win32_test_allocations == lib_base_win32_test_releases);
    return 0;
}
