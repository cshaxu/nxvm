#include "lib/types/test_interface.h"
#include "emulator/session/event_queue.h"
#include "lib/base/sync_interface.h"

typedef struct emulator_session_test_probe {
    lib_base_sync_mutex *mutex;
    lib_base_sync_event *entered;
    lib_base_sync_event *go;
    emulator_session_queue queue;
    lib_u32 count;
} emulator_session_test_probe;

static void emulator_session_test_producer(void *opaque, const lib_base_sync_task *task)
{
    emulator_session_test_probe *p = opaque;
    lib_u32 i;
    (void)task;
    lib_base_sync_event_signal(p->entered);
    lib_test_assert(lib_base_sync_event_wait(p->go, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    for (i = 0; i < 1000u; ++i) {
        lib_base_sync_mutex_lock(p->mutex);
        lib_test_assert(emulator_session_queue_push_frame_completed(&p->queue, p->count + 1u));
        ++p->count;
        lib_base_sync_mutex_unlock(p->mutex);
    }
}

int main(void)
{
    emulator_session_test_probe p = { 0 };
    lib_base_sync_task *a = LIB_NULL, *b = LIB_NULL;
    emulator_session_event event = { 0 };
    lib_u32 i;
    lib_test_assert(lib_base_sync_mutex_create(&p.mutex) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &p.entered) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &p.go) == LIB_STATUS_OK);
    lib_test_assert(emulator_session_queue_initialize(&p.queue));
    lib_test_assert(!emulator_session_queue_take(&p.queue, LIB_FALSE, &event));
    /* Force growth before a consumer exists; no fixed-capacity silent loss. */
    for (i = 0; i < 1000u; ++i)
        lib_test_assert(emulator_session_queue_push_frame_completed(&p.queue, i + 1u));
    for (i = 0; i < 1000u; ++i) {
        lib_test_assert(emulator_session_queue_take(&p.queue, LIB_FALSE, &event));
        lib_test_assert(event.run_generation == i + 1u);
    }
    lib_test_assert(!emulator_session_queue_take(&p.queue, LIB_FALSE, &event));
    lib_base_sync_mutex_lock(p.mutex);
    lib_test_assert(lib_base_sync_task_create(emulator_session_test_producer, &p, &a) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(p.entered, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_base_sync_event_reset(p.entered);
    lib_test_assert(lib_base_sync_task_create(emulator_session_test_producer, &p, &b) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(p.entered, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_base_sync_event_signal(p.go);
    lib_test_assert(p.count == 0u);
    lib_base_sync_mutex_unlock(p.mutex);
    for (i = 0; i < 2000u; ++i) {
        lib_test_assert(emulator_session_queue_take(&p.queue, LIB_TRUE, &event));
        lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_FRAME_COMPLETED);
        lib_test_assert(event.run_generation == i + 1u);
    }
    lib_base_sync_task_destroy(a);
    lib_base_sync_task_destroy(b);
    lib_test_assert(p.count == 2000u);
    lib_test_assert(!emulator_session_queue_take(&p.queue, LIB_FALSE, &event));
    lib_test_assert(emulator_session_queue_push_console_failed(&p.queue));
    lib_test_assert(emulator_session_queue_take(&p.queue, LIB_FALSE, &event));
    lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_CONSOLE_FAILED);
    lib_test_assert(!emulator_session_queue_take(&p.queue, LIB_FALSE, &event));
    emulator_session_queue_dispose(&p.queue);
    lib_base_sync_event_destroy(p.go);
    lib_base_sync_event_destroy(p.entered);
    lib_base_sync_mutex_destroy(p.mutex);

    return 0;
}
