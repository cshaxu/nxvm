#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "sync_fakes.h"
static lib_u32 lib_base_linux_test_allocations, lib_base_linux_test_releases;
static void *lib_base_linux_test_allocate(lib_size count, lib_size size)
{ ++lib_base_linux_test_allocations; return lib_allocate_zero(count, size); }
static void *lib_base_linux_test_allocate_plain(lib_size size)
{ ++lib_base_linux_test_allocations; return lib_allocate(size); }
static void lib_base_linux_test_release(void *memory)
{ if (memory) ++lib_base_linux_test_releases; lib_release(memory); }
#undef lib_allocate_zero
#undef lib_allocate
#undef lib_release
#define lib_allocate_zero lib_base_linux_test_allocate
#define lib_allocate lib_base_linux_test_allocate_plain
#define lib_release lib_base_linux_test_release
#include "lib/base/linux/sync.c"

static lib_base_sync_event *lib_base_linux_test_signal_event;
static void lib_base_linux_test_task_entry(void *context, const lib_base_sync_task *task)
{
    lib_test_assert(task == *(lib_base_sync_task **)context);
    lib_test_assert(lib_base_sync_wait_any(LIB_NULL, 0u, task, 0, LIB_NULL) == LIB_BASE_SYNC_WAIT_CANCELLED);
}
static void lib_base_linux_test_signal_on_second_wait(void)
{
    if (lib_base_linux_test_wait_calls != 2) return; /* First return is spurious. */
    if (lib_base_linux_test_signal_event) lib_base_sync_event_signal(lib_base_linux_test_signal_event);
}

int main(void)
{
    lib_base_sync_event *events[2];
    lib_u32 index;
    lib_i32 failure;
    lib_base_sync_mutex *mutex = (void *)1;

    lib_base_linux_test_fail_init_step = 1; lib_base_linux_test_init_step = 0;
    lib_test_assert(lib_base_sync_mutex_create(&mutex) == LIB_STATUS_IO_ERROR);
    lib_test_assert(mutex == LIB_NULL && lib_base_linux_test_live_mutexes == 0);
    lib_base_linux_test_fail_init_step = 0; lib_base_linux_test_init_step = 0;
    lib_test_assert(lib_base_sync_mutex_create(&mutex) == LIB_STATUS_OK);
    lib_test_assert(lib_base_linux_test_live_mutexes == 1);
    lib_base_sync_mutex_lock(mutex);
    lib_test_assert(mutex->gate.locked);
    lib_base_sync_condition *condition = (void *)1;
    lib_base_linux_test_default_attributes = LIB_TRUE;
    lib_base_linux_test_fail_init_step = lib_base_linux_test_init_step + 1;
    lib_test_assert(lib_base_sync_condition_create(&condition) == LIB_STATUS_IO_ERROR);
    lib_test_assert(condition == LIB_NULL);
    lib_base_sync_condition_destroy(condition);
    lib_test_assert(lib_base_sync_condition_create(&condition) == LIB_STATUS_OK);
    lib_base_linux_test_default_attributes = LIB_FALSE;
    lib_test_assert(lib_base_sync_condition_wait(condition, mutex) && mutex->gate.locked);
    lib_base_linux_test_wait_result = 5;
    lib_test_assert(!lib_base_sync_condition_wait(condition, mutex));
    lib_test_assert(mutex->gate.locked);
    lib_base_linux_test_wait_result = 0;
    lib_base_sync_condition_notify(condition);
    lib_base_sync_condition_destroy(condition);
    lib_test_assert(lib_base_linux_test_live_conditions == 0);
    lib_base_linux_test_wait_calls = 0;
    lib_base_sync_mutex_unlock(mutex);
    lib_test_assert(!mutex->gate.locked);
    lib_base_sync_mutex_destroy(mutex);
    lib_base_sync_mutex_destroy(LIB_NULL);
    lib_test_assert(lib_base_linux_test_live_mutexes == 0);

    /* Base one-time condition preparation has three fallible stages. */
    for (failure = 1; failure <= 3; ++failure) {
        lib_base_linux_test_fail_init_step = failure; lib_base_linux_test_init_step = 0;
        lib_base_linux_sync_once = LIB_LINUX_PTHREAD_ONCE_INIT;
        lib_base_linux_sync_init_status = -1;
        events[0] = (void *)1;
        lib_base_sync_event_destroy(LIB_NULL);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &events[0]) == LIB_STATUS_IO_ERROR);
        lib_test_assert(events[0] == LIB_NULL && lib_base_linux_test_live_conditions == 0 && lib_base_linux_test_live_attributes == 0);
    }
    lib_base_linux_sync_once = LIB_LINUX_PTHREAD_ONCE_INIT;
    lib_base_linux_test_fail_init_step = 0; lib_base_linux_test_init_step = 0;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &lib_base_linux_test_signal_event) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_base_linux_test_signal_event, 0) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_test_assert(lib_base_sync_event_signal(lib_base_linux_test_signal_event) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_signal(lib_base_linux_test_signal_event) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(lib_base_linux_test_signal_event, 0) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_wait(lib_base_linux_test_signal_event, 0) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_base_linux_test_wait_hook = lib_base_linux_test_signal_on_second_wait;
    lib_test_assert(lib_base_sync_event_wait(lib_base_linux_test_signal_event, 250) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_linux_test_wait_calls == 2 && lib_base_linux_test_observed_deadline.tv_sec == 101 &&
        lib_base_linux_test_observed_deadline.tv_nsec == 150000000L);
    lib_base_linux_test_wait_calls = 0;
    lib_test_assert(lib_base_sync_event_wait(lib_base_linux_test_signal_event, LIB_UINT32_MAX) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_linux_test_wait_calls == 2);
    lib_base_linux_test_wait_hook = LIB_NULL; lib_base_linux_test_wait_calls = 0; lib_base_linux_test_wait_result = LIB_LINUX_ETIMEDOUT;
    lib_test_assert(lib_base_sync_event_wait(lib_base_linux_test_signal_event, 1) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_base_linux_test_wait_calls = 0; lib_base_linux_test_wait_result = 5;
    lib_test_assert(lib_base_sync_event_wait(lib_base_linux_test_signal_event, LIB_UINT32_MAX) == LIB_BASE_SYNC_WAIT_FAULT);
    lib_base_linux_test_clock_failure = 1;
    lib_test_assert(lib_base_sync_event_wait(lib_base_linux_test_signal_event, 1) == LIB_BASE_SYNC_WAIT_FAULT);
    lib_base_linux_test_clock_failure = 0;
    lib_base_linux_test_fail_lock = 1;
    lib_test_assert(lib_base_sync_event_signal(lib_base_linux_test_signal_event) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_base_sync_event_reset(lib_base_linux_test_signal_event) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!lib_base_linux_sync_lock.locked);
    lib_base_linux_test_fail_lock = 0; lib_base_linux_test_fail_signal = 1;
    lib_test_assert(lib_base_sync_event_signal(lib_base_linux_test_signal_event) == LIB_STATUS_IO_ERROR);
    lib_test_assert(!lib_base_linux_sync_lock.locked);
    lib_base_linux_test_fail_signal = 0; lib_base_linux_test_fail_unlock = 1;
    lib_test_assert(lib_base_sync_event_signal(lib_base_linux_test_signal_event) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_base_sync_event_reset(lib_base_linux_test_signal_event) == LIB_STATUS_IO_ERROR);
    lib_test_assert(lib_base_sync_event_wait(lib_base_linux_test_signal_event, 0) == LIB_BASE_SYNC_WAIT_FAULT);
    lib_base_linux_test_fail_unlock = 0;
    lib_base_sync_event_destroy(lib_base_linux_test_signal_event); lib_base_linux_test_signal_event = LIB_NULL;
    lib_test_assert(lib_base_linux_test_live_mutexes == 0 && lib_base_linux_test_live_conditions == 1 && lib_base_linux_test_live_attributes == 0);

    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &events[0]) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &events[1]) == LIB_STATUS_OK);
    lib_base_linux_test_signal_event = events[1]; lib_base_linux_test_wait_calls = 0; lib_base_linux_test_wait_result = 0;
    lib_base_linux_test_wait_hook = lib_base_linux_test_signal_on_second_wait;
    lib_test_assert(lib_base_sync_wait_any(events, 2, LIB_NULL, 250, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 1);
    lib_test_assert(lib_base_linux_test_wait_calls == 2 && lib_base_linux_test_observed_deadline.tv_sec == 101 &&
        lib_base_linux_test_observed_deadline.tv_nsec == 150000000L);
    lib_test_assert(lib_base_sync_wait_any(events, 2, LIB_NULL, 0, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 1);
    lib_base_sync_event_reset(events[1]);
    lib_base_linux_test_signal_event = events[0]; lib_base_linux_test_wait_calls = 0;
    lib_test_assert(lib_base_sync_wait_any(events, 2, LIB_NULL, LIB_UINT32_MAX, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 0);
    lib_test_assert(lib_base_linux_test_wait_calls == 2);
    lib_test_assert(lib_base_sync_wait_any(events, 2, LIB_NULL, 0, &index) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_base_linux_test_wait_hook = LIB_NULL; lib_base_linux_test_wait_calls = 0; lib_base_linux_test_wait_result = LIB_LINUX_ETIMEDOUT;
    lib_test_assert(lib_base_sync_wait_any(events, 2, LIB_NULL, 1, &index) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_base_linux_test_wait_calls = 0; lib_base_linux_test_wait_result = 5;
    lib_test_assert(lib_base_sync_wait_any(events, 2, LIB_NULL, LIB_UINT32_MAX, &index) == LIB_BASE_SYNC_WAIT_FAULT);
    lib_base_linux_test_clock_failure = 1;
    lib_test_assert(lib_base_sync_wait_any(events, 2, LIB_NULL, 1, &index) == LIB_BASE_SYNC_WAIT_FAULT);
    lib_test_assert(index == LIB_UINT32_MAX);
    lib_test_assert(!lib_base_linux_sync_lock.locked && lib_base_linux_test_sleep_calls == 0);
    lib_base_linux_test_interrupt_sleep = 1;
    lib_base_sync_sleep_milliseconds(250);
    lib_test_assert(lib_base_linux_test_sleep_calls == 2);
    lib_base_sync_yield();
    lib_test_assert(lib_base_linux_test_yield_calls == 1u);
    {
        lib_base_sync_task *task;
        lib_u32 before = lib_base_linux_test_allocations;
        lib_test_assert(lib_base_sync_task_create(lib_base_linux_test_task_entry, &task, &task) == LIB_STATUS_OK);
        lib_test_assert(lib_base_linux_test_allocations == before + 2); /* Task + existing cancellation Event. */
        lib_test_assert(lib_base_sync_wait_any(events, 2, task, 0, &index) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
        lib_test_assert(index == LIB_UINT32_MAX);
        lib_test_assert(lib_base_sync_event_signal(events[1]) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_wait_any(events, 2, task, 0, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 1);
        lib_test_assert(lib_base_sync_event_signal(events[0]) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_platform_event_wait_many(events, 2, 0, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 0);
        lib_test_assert(lib_base_sync_platform_event_wait_many(events, 2, 0, &index) == LIB_BASE_SYNC_WAIT_SIGNALED && index == 1);
        lib_base_sync_event_destroy(events[0]);
        lib_base_sync_event_destroy(events[1]);
        lib_base_linux_test_fail_join = 1;
        lib_test_assert(lib_base_sync_task_destroy(task) == LIB_STATUS_IO_ERROR);
        lib_test_assert(lib_base_linux_test_allocations == lib_base_linux_test_releases + 2 && lib_base_linux_test_thread_joins == 1);
        lib_test_assert(!((struct lib_base_linux_sync_task *)task)->joined);
        lib_base_linux_test_fail_join = 0;
        lib_test_assert(lib_base_sync_task_join(task) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_task_destroy(task) == LIB_STATUS_OK);
        lib_test_assert(lib_base_linux_test_thread_joins == 2 && lib_base_linux_test_allocations == lib_base_linux_test_releases);
        lib_base_linux_test_fail_thread = 1;
        lib_test_assert(lib_base_sync_task_create(lib_base_linux_test_task_entry, &task, &task) == LIB_STATUS_IO_ERROR);
        lib_test_assert(task == LIB_NULL && lib_base_linux_test_allocations == lib_base_linux_test_releases);
    }
    return 0;
}
