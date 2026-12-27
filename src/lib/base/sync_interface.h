#ifndef LIB_BASE_SYNC_INTERFACE_H
#define LIB_BASE_SYNC_INTERFACE_H

#include "lib/types/scalar_interface.h"

typedef enum lib_base_sync_wait_result {
    LIB_BASE_SYNC_WAIT_SIGNALED,
    LIB_BASE_SYNC_WAIT_CANCELLED,
    LIB_BASE_SYNC_WAIT_TIMED_OUT,
    LIB_BASE_SYNC_WAIT_INVALID_ARGUMENT,
    LIB_BASE_SYNC_WAIT_FAULT
} lib_base_sync_wait_result;

typedef struct lib_base_sync_event lib_base_sync_event;
typedef enum lib_base_sync_event_mode {
    LIB_BASE_SYNC_EVENT_MANUAL_RESET,
    LIB_BASE_SYNC_EVENT_AUTO_RESET
} lib_base_sync_event_mode;
typedef struct lib_base_sync_mutex lib_base_sync_mutex;
typedef struct lib_base_sync_condition lib_base_sync_condition;
typedef struct lib_base_sync_task lib_base_sync_task;

/* All create calls require a writable result slot. Task entry must be valid.
 * On failure the slot is cleared. */

/* Blocking mutual exclusion. A live mutex is required for lock/unlock.
 * Recursive locking is forbidden; only the owning thread may unlock.
 * Destroy requires no owner or waiters; destroying NULL is harmless. */
lib_status lib_base_sync_mutex_create(lib_base_sync_mutex **out_mutex);
void lib_base_sync_mutex_destroy(lib_base_sync_mutex *mutex);
void lib_base_sync_mutex_lock(lib_base_sync_mutex *mutex);
void lib_base_sync_mutex_unlock(lib_base_sync_mutex *mutex);

/* Wait atomically releases the held mutex and reacquires it before
 * returning, including on failure (false). Recheck the predicate in a
 * loop. Notify wakes one waiter and is not stored. Destroy only after
 * all users have left; destroying NULL is harmless. */
lib_status lib_base_sync_condition_create(lib_base_sync_condition **out_condition);
void lib_base_sync_condition_destroy(lib_base_sync_condition *condition);
lib_bool lib_base_sync_condition_wait(lib_base_sync_condition *condition,
    lib_base_sync_mutex *mutex);
void lib_base_sync_condition_notify(lib_base_sync_condition *condition);

typedef void (*lib_base_sync_task_entry)(void *context,
    const lib_base_sync_task *task);

void lib_base_sync_sleep_milliseconds(lib_u32 milliseconds);
void lib_base_sync_yield(void);
/* Initially nonsignaled. Manual reset stays signaled until reset; auto reset
 * releases one waiter per observed signal. Repeated signals may coalesce.
 * Signal/reset require a live event and return IO_ERROR on native failure.
 * Destroy requires all users/waiters quiescent. */
lib_status lib_base_sync_event_create(lib_base_sync_event_mode mode,
    lib_base_sync_event **out_event);
void lib_base_sync_event_destroy(lib_base_sync_event *event);
lib_status lib_base_sync_event_signal(lib_base_sync_event *event);
lib_status lib_base_sync_event_reset(lib_base_sync_event *event);
lib_base_sync_wait_result lib_base_sync_event_wait(lib_base_sync_event *event,
    lib_u32 timeout_milliseconds);
/* Cancellation wins when it is observable together with an event; otherwise
 * the lowest event index wins. */
lib_base_sync_wait_result lib_base_sync_wait_any(lib_base_sync_event *const *events,
    lib_u32 event_count, const lib_base_sync_task *cancel_task,
    lib_u32 timeout_milliseconds, lib_u32 *out_event_index);
lib_status lib_base_sync_task_create(lib_base_sync_task_entry entry, void *context,
    lib_base_sync_task **out_task);
lib_status lib_base_sync_task_request_cancel(lib_base_sync_task *task);
lib_bool lib_base_sync_task_cancelled(const lib_base_sync_task *task);
/* The owner serializes join, destroy and reap outside the task itself.
 * Join waits for exit and retains ownership. Destroy cancels and joins.
 * Failure retains the task and requires its context to stay alive. Once
 * joined, destroy consumes the task and reports OK even if handle cleanup
 * fails. Use reap below for explicit thread-handle diagnostics.
 * Both join and destroy accept NULL as a successful no-op. */
lib_status lib_base_sync_task_join(lib_base_sync_task *task);
lib_status lib_base_sync_task_destroy(lib_base_sync_task *task);

/* Reap a non-NULL task after a separate cancellation attempt. Without wait,
 * reclaim only a confirmed exit. A provider without a nonblocking join
 * requires a prior successful join. INTERNAL_ERROR retains ownership.
 * OK and IO_ERROR (thread handle close failed) both consume the task. */
lib_status lib_base_sync_task_reap(lib_base_sync_task *task, lib_bool wait);

#endif
