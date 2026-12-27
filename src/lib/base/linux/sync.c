#define _POSIX_C_SOURCE 200809L

#include "lib/types/memory_interface.h"
#include "lib/base/sync.h"

#include "lib/types/os_sync_interface.h"
#include "lib/types/os_clock_interface.h"

struct lib_base_sync_mutex { lib_linux_pthread_mutex_t gate; };

lib_status lib_base_sync_mutex_create(lib_base_sync_mutex **out_mutex)
{
    lib_base_sync_mutex *mutex;
    *out_mutex = LIB_NULL;
    mutex = lib_allocate(sizeof(*mutex));
    if (mutex == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    if (lib_linux_pthread_mutex_init(&mutex->gate, LIB_NULL) != 0) {
        lib_release(mutex);
        return LIB_STATUS_IO_ERROR;
    }
    *out_mutex = mutex;
    return LIB_STATUS_OK;
}

void lib_base_sync_mutex_destroy(lib_base_sync_mutex *mutex)
{
    if (mutex == LIB_NULL) return;
    (void)lib_linux_pthread_mutex_destroy(&mutex->gate);
    lib_release(mutex);
}

void lib_base_sync_mutex_lock(lib_base_sync_mutex *mutex)
{ (void)lib_linux_pthread_mutex_lock(&mutex->gate); }
void lib_base_sync_mutex_unlock(lib_base_sync_mutex *mutex)
{ (void)lib_linux_pthread_mutex_unlock(&mutex->gate); }

struct lib_base_sync_condition { lib_linux_pthread_cond_t native; };

lib_status lib_base_sync_condition_create(lib_base_sync_condition **out_condition)
{
    lib_base_sync_condition *condition = lib_allocate(sizeof(*condition));
    *out_condition = LIB_NULL;
    if (condition == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    if (lib_linux_pthread_cond_init(&condition->native, LIB_NULL) != 0) {
        lib_release(condition);
        return LIB_STATUS_IO_ERROR;
    }
    *out_condition = condition;
    return LIB_STATUS_OK;
}

void lib_base_sync_condition_destroy(lib_base_sync_condition *condition)
{
    if (condition == LIB_NULL) return;
    (void)lib_linux_pthread_cond_destroy(&condition->native);
    lib_release(condition);
}

lib_bool lib_base_sync_condition_wait(lib_base_sync_condition *condition,
    lib_base_sync_mutex *mutex)
{ return lib_linux_pthread_cond_wait(&condition->native, &mutex->gate) == 0; }

void lib_base_sync_condition_notify(lib_base_sync_condition *condition)
{ (void)lib_linux_pthread_cond_signal(&condition->native); }

struct lib_base_sync_event {
    lib_bool signaled;
    lib_bool manual_reset;
};
struct lib_base_linux_sync_task {
    lib_base_sync_task task;
    lib_linux_pthread_t thread; lib_bool joined;
};

/* One synchronization boundary for wait-any predicates, not a polling loop
 * or one condition per event which cannot wake a multi-event waiter. */
static lib_linux_pthread_mutex_t lib_base_linux_sync_lock = LIB_LINUX_PTHREAD_MUTEX_INITIALIZER;
static lib_linux_pthread_cond_t lib_base_linux_sync_changed;
static lib_linux_pthread_once_t lib_base_linux_sync_once = LIB_LINUX_PTHREAD_ONCE_INIT;
static lib_i32 lib_base_linux_sync_init_status = -1;

static void lib_base_linux_sync_initialize(void)
{
    lib_linux_pthread_condattr_t attributes;
    if (lib_linux_pthread_condattr_init(&attributes) != 0) return;
    if (lib_linux_pthread_condattr_setclock(&attributes, LIB_LINUX_CLOCK_MONOTONIC) == 0)
        lib_base_linux_sync_init_status = lib_linux_pthread_cond_init(&lib_base_linux_sync_changed, &attributes);
    (void)lib_linux_pthread_condattr_destroy(&attributes);
}

static lib_bool lib_base_linux_sync_deadline(lib_u32 milliseconds,
    lib_linux_timespec *deadline)
{
    if (lib_linux_clock_gettime(LIB_LINUX_CLOCK_MONOTONIC, deadline) != 0) return LIB_FALSE;
    deadline->tv_sec += (lib_linux_time_t)(milliseconds / 1000u);
    deadline->tv_nsec += (long)(milliseconds % 1000u) * 1000000L;
    if (deadline->tv_nsec >= 1000000000L) {
        ++deadline->tv_sec; deadline->tv_nsec -= 1000000000L;
    }
    return LIB_TRUE;
}

static void *lib_base_linux_sync_main(void *opaque)
{
    struct lib_base_linux_sync_task *state = opaque;
    state->task.entry(state->task.context, &state->task);
    return LIB_NULL;
}

void lib_base_sync_sleep_milliseconds(lib_u32 milliseconds)
{
    lib_linux_timespec duration = { (lib_linux_time_t)(milliseconds / 1000u),
        (long)(milliseconds % 1000u) * 1000000L };
    while (lib_linux_nanosleep(&duration, &duration) != 0 &&
        lib_linux_errno == LIB_LINUX_EINTR) { }
}
void lib_base_sync_yield(void) { (void)lib_linux_sched_yield(); }

lib_status lib_base_sync_platform_event_create(lib_bool manual_reset,
    lib_base_sync_event **out_event)
{
    lib_base_sync_event *event;
    if (lib_linux_pthread_once(&lib_base_linux_sync_once, lib_base_linux_sync_initialize) != 0 ||
        lib_base_linux_sync_init_status != 0) return LIB_STATUS_IO_ERROR;
    event = lib_allocate_zero(1u, sizeof(*event));
    if (event == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    event->manual_reset = manual_reset;
    *out_event = event;
    return LIB_STATUS_OK;
}
void lib_base_sync_event_destroy(lib_base_sync_event *event)
{
    lib_release(event);
}
lib_status lib_base_sync_event_signal(lib_base_sync_event *event)
{
    lib_i32 result;
    if (lib_linux_pthread_mutex_lock(&lib_base_linux_sync_lock) != 0) return LIB_STATUS_IO_ERROR;
    event->signaled = LIB_TRUE;
    result = lib_linux_pthread_cond_broadcast(&lib_base_linux_sync_changed);
    if (lib_linux_pthread_mutex_unlock(&lib_base_linux_sync_lock) != 0) return LIB_STATUS_IO_ERROR;
    return result == 0 ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}
lib_status lib_base_sync_event_reset(lib_base_sync_event *event)
{
    if (lib_linux_pthread_mutex_lock(&lib_base_linux_sync_lock) != 0) return LIB_STATUS_IO_ERROR;
    event->signaled = LIB_FALSE;
    return lib_linux_pthread_mutex_unlock(&lib_base_linux_sync_lock) == 0 ?
        LIB_STATUS_OK : LIB_STATUS_IO_ERROR;
}

lib_base_sync_wait_result lib_base_sync_platform_event_wait_many(
    lib_base_sync_event *const *events, lib_u32 event_count,
    lib_u32 timeout_milliseconds, lib_u32 *out_event_index)
{
    lib_u32 index;
    lib_linux_timespec deadline;
    lib_i32 result = 0;
    lib_base_sync_wait_result outcome = LIB_BASE_SYNC_WAIT_TIMED_OUT;
    if (timeout_milliseconds != 0u && timeout_milliseconds != LIB_UINT32_MAX &&
        !lib_base_linux_sync_deadline(timeout_milliseconds, &deadline)) return LIB_BASE_SYNC_WAIT_FAULT;
    if (lib_linux_pthread_mutex_lock(&lib_base_linux_sync_lock) != 0) return LIB_BASE_SYNC_WAIT_FAULT;
    for (;;) {
        if (result != 0 && result != LIB_LINUX_ETIMEDOUT) break;
        for (index = 0u; index < event_count; ++index) {
            lib_base_sync_event *event = events[index];
            if (event->signaled != LIB_FALSE) {
                if (!event->manual_reset) event->signaled = LIB_FALSE;
                *out_event_index = index;
                outcome = LIB_BASE_SYNC_WAIT_SIGNALED;
                goto done;
            }
        }
        if (timeout_milliseconds == 0u || result != 0) break;
        result = timeout_milliseconds == LIB_UINT32_MAX ?
            lib_linux_pthread_cond_wait(&lib_base_linux_sync_changed, &lib_base_linux_sync_lock) :
            lib_linux_pthread_cond_timedwait(&lib_base_linux_sync_changed, &lib_base_linux_sync_lock, &deadline);
    }
done:
    if (lib_linux_pthread_mutex_unlock(&lib_base_linux_sync_lock) != 0) return LIB_BASE_SYNC_WAIT_FAULT;
    return result == 0 || result == LIB_LINUX_ETIMEDOUT ? outcome : LIB_BASE_SYNC_WAIT_FAULT;
}

lib_status lib_base_sync_platform_task_create(lib_base_sync_task_entry entry,
    void *context, lib_base_sync_event *cancellation, lib_base_sync_task **out_task)
{
    struct lib_base_linux_sync_task *task;
    task = lib_allocate_zero(1u, sizeof(*task));
    if (task == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    task->task.entry = entry; task->task.context = context;
    task->task.cancellation = cancellation;
    if (lib_linux_pthread_create(&task->thread, LIB_NULL, lib_base_linux_sync_main, task) != 0) {
        lib_release(task); return LIB_STATUS_IO_ERROR;
    }
    *out_task = &task->task; return LIB_STATUS_OK;
}
lib_status lib_base_sync_platform_task_join(lib_base_sync_task *task, lib_bool wait)
{
    struct lib_base_linux_sync_task *state = (struct lib_base_linux_sync_task *)task;
    if (state->joined == LIB_FALSE) {
        if (!wait) return LIB_STATUS_IO_ERROR;
        if (lib_linux_pthread_join(state->thread, LIB_NULL) != 0)
            return LIB_STATUS_IO_ERROR;
        state->joined = LIB_TRUE;
    }
    return LIB_STATUS_OK;
}
lib_status lib_base_sync_platform_task_destroy(lib_base_sync_task *task)
{ lib_release(task); return LIB_STATUS_OK; }
