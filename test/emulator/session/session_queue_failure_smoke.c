#include "lib/types/test_interface.h"
#include "emulator/session/control.h"

static lib_i32 fail_allocation, fail_mutex, fail_event, fail_signal;
static lib_u32 blocks, mutexes, events;
static void *allocate(lib_size count, lib_size size)
{
    void *p = fail_allocation ? LIB_NULL : lib_allocate_zero(count, size);
    if (p != LIB_NULL) ++blocks;
    return p;
}
static void release(void *p)
{
    if (p != LIB_NULL) { lib_test_assert(blocks != 0u); --blocks; }
    lib_release(p);
}
static lib_status create_mutex(base_sync_mutex **out)
{
    if (fail_mutex) { *out = LIB_NULL; return LIB_STATUS_NO_MEMORY; }
    lib_status status = base_sync_mutex_create(out);
    if (status == LIB_STATUS_OK) ++mutexes;
    return status;
}
static void destroy_mutex(base_sync_mutex *p)
{
    if (p != LIB_NULL) { lib_test_assert(mutexes != 0u); --mutexes; }
    base_sync_mutex_destroy(p);
}
static lib_status create_event(base_sync_event_mode mode, base_sync_event **out)
{
    if (fail_event) { *out = LIB_NULL; return LIB_STATUS_NO_MEMORY; }
    lib_status status = base_sync_event_create(mode, out);
    if (status == LIB_STATUS_OK) ++events;
    return status;
}
static void destroy_event(base_sync_event *p)
{
    if (p != LIB_NULL) { lib_test_assert(events != 0u); --events; }
    base_sync_event_destroy(p);
}
static lib_status signal_event(base_sync_event *event)
{
    if (fail_signal) { fail_signal = 0; return LIB_STATUS_IO_ERROR; }
    return base_sync_event_signal(event);
}
#define base_sync_mutex_create create_mutex
#define base_sync_mutex_destroy destroy_mutex
#define base_sync_event_create create_event
#define base_sync_event_destroy destroy_event
#define base_sync_event_signal signal_event
#define lib_release release
#define lib_allocate_zero allocate
#include "emulator/session/control.c"

int main(void)
{
    emulator_session_queue storage = { 0 }, *queue = &storage;
    emulator_session_event event;
    kvm_input_event key = { 0 };
    lib_u32 i, round;
    lib_test_assert(!emulator_session_queue_initialize(LIB_NULL));
    emulator_session_queue_dispose(LIB_NULL);
    for (i = 0u; i < 3u; ++i) {
        fail_mutex = i == 0u;
        fail_allocation = i == 1u;
        fail_event = i == 2u;
        lib_test_assert(!emulator_session_queue_initialize(queue));
        lib_test_assert(queue->lock == LIB_NULL && queue->events == LIB_NULL && queue->available == LIB_NULL);
        lib_test_assert(blocks == 0u && mutexes == 0u && events == 0u);
        emulator_session_queue_dispose(queue);
    }
    fail_mutex = fail_allocation = fail_event = 0;
    lib_test_assert(emulator_session_queue_initialize(queue));
    lib_test_assert(blocks == 1u && mutexes == 1u && events == 1u);
    fail_signal = 1;
    lib_test_assert(!emulator_session_queue_push_runtime_completed(queue,
        EMULATOR_SESSION_MACHINE_PAUSED, 7u));
    lib_test_assert(emulator_session_queue_take(queue, &event, 0u));
    lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_QUEUE_DELIVERY_FAILED &&
        event.value.queue_delivery_status == LIB_STATUS_IO_ERROR);
    lib_test_assert(!emulator_session_queue_take(queue, &event, 0u));
    for (round = 0u; round < 2u; ++round) {
        for (i = 0u; i < 64u; ++i)
            lib_test_assert(emulator_session_queue_push_frame_completed(queue, i + 1u));
        fail_allocation = 1;
        /* Reverse arrival order still retains the original class priority. */
        lib_test_assert(!emulator_session_queue_push_runtime_completed(queue,
            EMULATOR_SESSION_MACHINE_PAUSED, 20u + round));
        lib_test_assert(!emulator_session_queue_push_console_failed(queue));
        key.source_identity = 100u + round;
        lib_test_assert(!emulator_session_queue_push_kvm_for_run(queue, &key, 30u + round));
        key.source_identity = 999u;
        lib_test_assert(!emulator_session_queue_push_kvm_for_run(queue, &key, 999u));
        for (i = 0u; i < 64u; ++i) {
            lib_test_assert(emulator_session_queue_take(queue, &event, 0u));
            lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_FRAME_COMPLETED);
            lib_test_assert(event.run_generation == i + 1u);
        }
        lib_test_assert(emulator_session_queue_take(queue, &event, 0u));
        lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_KVM_DELIVERY_FAILED);
        lib_test_assert(event.run_generation == 30u + round);
        lib_test_assert(event.value.delivery_failure.source_identity == 100u + round);
        lib_test_assert(event.value.delivery_failure.status == LIB_STATUS_NO_MEMORY);
        lib_test_assert(emulator_session_queue_take(queue, &event, 0u));
        lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_QUEUE_DELIVERY_FAILED);
        lib_test_assert(event.run_generation == 20u + round);
        lib_test_assert(event.value.queue_delivery_status == LIB_STATUS_NO_MEMORY);
        lib_test_assert(!emulator_session_queue_take(queue, &event, 0u));
        fail_allocation = 0;
    }
    lib_test_assert(emulator_session_queue_push_console_failed(queue));
    lib_test_assert(emulator_session_queue_take(queue, &event, 0u));
    lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_CONSOLE_FAILED);
    emulator_session_queue_dispose(queue);
    lib_test_assert(blocks == 0u && mutexes == 0u && events == 0u);
    lib_test_assert(emulator_session_queue_initialize(queue));
    lib_test_assert(!emulator_session_queue_take(queue, &event, 0u));
    emulator_session_queue_dispose(queue);
    lib_test_assert(blocks == 0u && mutexes == 0u && events == 0u);
    return 0;
}
