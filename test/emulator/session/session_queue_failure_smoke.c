#include "lib/base/keyboard_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "emulator/session/event_queue.h"

static lib_i32 emulator_session_test_fail_allocation, emulator_session_test_fail_mutex, emulator_session_test_fail_condition, emulator_session_test_fail_wait;
static lib_u32 emulator_session_test_blocks, emulator_session_test_mutexes, emulator_session_test_conditions;
static void *emulator_session_test_allocate(lib_size count, lib_size size)
{
    void *p = emulator_session_test_fail_allocation ? LIB_NULL : lib_allocate_zero(count, size);
    if (p != LIB_NULL) ++emulator_session_test_blocks;
    return p;
}
static void emulator_session_test_release(void *p)
{
    if (p != LIB_NULL) { lib_test_assert(emulator_session_test_blocks != 0u); --emulator_session_test_blocks; }
    lib_release(p);
}
static lib_status emulator_session_test_create_mutex(lib_base_sync_mutex **out_mutex)
{
    if (emulator_session_test_fail_mutex) { *out_mutex = LIB_NULL; return LIB_STATUS_NO_MEMORY; }
    lib_status status = lib_base_sync_mutex_create(out_mutex);
    if (status == LIB_STATUS_OK) ++emulator_session_test_mutexes;
    return status;
}
static void emulator_session_test_destroy_mutex(lib_base_sync_mutex *p)
{
    if (p != LIB_NULL) { lib_test_assert(emulator_session_test_mutexes != 0u); --emulator_session_test_mutexes; }
    lib_base_sync_mutex_destroy(p);
}
static lib_status emulator_session_test_create_condition(lib_base_sync_condition **out_condition)
{
    if (emulator_session_test_fail_condition) { *out_condition = LIB_NULL; return LIB_STATUS_NO_MEMORY; }
    lib_status status = lib_base_sync_condition_create(out_condition);
    if (status == LIB_STATUS_OK) ++emulator_session_test_conditions;
    return status;
}
static void emulator_session_test_destroy_condition(lib_base_sync_condition *p)
{
    if (p != LIB_NULL) { lib_test_assert(emulator_session_test_conditions != 0u); --emulator_session_test_conditions; }
    lib_base_sync_condition_destroy(p);
}
static lib_base_sync_event *emulator_session_test_waiting;
static lib_bool emulator_session_test_wait(lib_base_sync_condition *condition, lib_base_sync_mutex *mutex)
{
    if (emulator_session_test_fail_wait) { emulator_session_test_fail_wait = 0; return LIB_FALSE; }
    lib_test_assert(emulator_session_test_waiting != LIB_NULL);
    lib_test_assert(lib_base_sync_event_signal(emulator_session_test_waiting) == LIB_STATUS_OK);
    return lib_base_sync_condition_wait(condition, mutex);
}
#define lib_base_sync_mutex_create emulator_session_test_create_mutex
#define lib_base_sync_mutex_destroy emulator_session_test_destroy_mutex
#define lib_base_sync_condition_create emulator_session_test_create_condition
#define lib_base_sync_condition_destroy emulator_session_test_destroy_condition
#define lib_base_sync_condition_wait emulator_session_test_wait
#define lib_release emulator_session_test_release
#define lib_allocate_zero emulator_session_test_allocate
static lib_u8 emulator_session_test_layout_modifiers;
static lib_bool emulator_session_test_map_scalar(lib_u32 scalar, lib_key_event *out_input)
{
    if (scalar != 'a') return LIB_FALSE;
    *out_input = (lib_key_event){ .key = 'A', .scan_code = 0x1e, .modifiers = emulator_session_test_layout_modifiers };
    return LIB_TRUE;
}
#define lib_base_keyboard_map_scalar emulator_session_test_map_scalar
#include "emulator/session/event_queue.c"
#undef lib_base_keyboard_map_scalar

static lib_key_event emulator_session_test_captured[24];
static lib_u32 emulator_session_test_attempts, emulator_session_test_reject_at;
static lib_bool emulator_session_test_capture_key(void *context, const kvm_types_input_event *event)
{
    (void)context;
    lib_test_assert(event->type == KVM_TYPES_EVENT_KEY && event->origin.identity == 1u &&
        event->origin.source == KVM_TYPES_INPUT_WINDOW);
    lib_test_assert(emulator_session_test_attempts < 24 && event->data.key.repeat_count == 1);
    emulator_session_test_captured[emulator_session_test_attempts++] = event->data.key;
    return emulator_session_test_attempts != emulator_session_test_reject_at;
}

static void emulator_session_test_dispatch(emulator_session_queue *queue, lib_key_event key, lib_u32 expected)
{
    kvm_types_input_event event = { .type = KVM_TYPES_EVENT_KEY, .origin = { 1, KVM_TYPES_INPUT_WINDOW }, .data.key = key };
    emulator_session_test_attempts = 0;
    lib_test_assert(emulator_session_dispatch_input(queue, &event, EMULATOR_SESSION_MACHINE_RUNNING,
        emulator_session_test_capture_key, LIB_NULL) == (emulator_session_test_reject_at == 0));
    lib_test_assert(emulator_session_test_attempts == expected);
}

static void emulator_session_test_check_held_chords(emulator_session_queue *queue, lib_key_event text)
{
    emulator_session_test_layout_modifiers = 7;
    for (lib_u32 held = 0; held < 16; ++held)
    for (lib_u32 side = 0; side < 8; ++side) {
        lib_key_event keys[] = {
            { .key = LIB_KEY_CONTROL, .scan_code = 0x1d, .flags = side & 1u },
            { .key = LIB_KEY_ALT, .scan_code = 0x38, .flags = (side >> 1) & 1u },
            { .key = LIB_KEY_SHIFT, .scan_code = side & 4 ? 0x36 : 0x2a },
            { .key = 'A', .scan_code = 0x1e }
        };
        lib_u32 count = 0;
        for (lib_u32 i = 0; i < 4; ++i) {
            if (!(held & (1u << i))) continue;
            keys[i].pressed = LIB_TRUE;
            emulator_session_test_dispatch(queue, keys[i], 1);
            keys[count++] = keys[i];
        }
        /* Each held key removes a make/break pair, except a held trigger still repeats. */
        lib_u32 strokes = 2 * (4 - count) + ((held >> 3) & 1u);
        lib_test_assert(queue->pressed_count == count);
        emulator_session_test_dispatch(queue, text, text.repeat_count * strokes);
        lib_test_assert(queue->pressed_count == count);
        for (lib_u32 i = 0; i < count; ++i) {
            for (lib_u32 j = 0; j < emulator_session_test_attempts; ++j)
                if (emulator_session_test_captured[j].key == keys[i].key) lib_test_assert(keys[i].key == 'A' && emulator_session_test_captured[j].pressed);
        }
        for (lib_u32 i = 0; i < count; ++i) {
            keys[i].pressed = LIB_FALSE;
            emulator_session_test_dispatch(queue, keys[i], 1);
        }
        lib_test_assert(queue->pressed_count == 0);
    }
}

static void emulator_session_test_synthesis(void)
{
    emulator_session_queue queue = { 0 };
    lib_key_event text = { .pressed = LIB_TRUE, .scalar = 'a', .repeat_count = 3 };
    for (emulator_session_test_layout_modifiers = 0; emulator_session_test_layout_modifiers < 8; ++emulator_session_test_layout_modifiers) {
        lib_u32 modifiers = 0;
        for (lib_u32 i = 0; i < 3; ++i) if (emulator_session_test_layout_modifiers & (1u << i)) ++modifiers;
        emulator_session_test_dispatch(&queue, text, 3 * (2 * modifiers + 2));
        lib_test_assert(emulator_session_test_captured[modifiers].key == 'A' &&
            emulator_session_test_captured[modifiers].modifiers == emulator_session_test_layout_modifiers);
        for (lib_u32 i = 0; i <= modifiers; ++i) {
            lib_key_event release_key = emulator_session_test_captured[2 * modifiers + 1 - i];
            lib_test_assert(emulator_session_test_captured[i].pressed && !release_key.pressed);
            lib_test_assert(emulator_session_test_captured[i].key == release_key.key);
        }
    }
    emulator_session_test_check_held_chords(&queue, text);
    emulator_session_test_layout_modifiers = LIB_KEY_MODIFIER_SHIFT;
    for (emulator_session_test_reject_at = 1; emulator_session_test_reject_at <= 4; ++emulator_session_test_reject_at)
        emulator_session_test_dispatch(&queue, text, emulator_session_test_reject_at);
    emulator_session_test_reject_at = 0;
    const lib_u32 scalars[] = { 0x1f600, 0x4e00, '<' };
    for (lib_size i = 0; i < 3; ++i) {
        text.scalar = scalars[i];
        emulator_session_test_dispatch(&queue, text, 3);
        for (lib_u32 j = 0; j < emulator_session_test_attempts; ++j)
            lib_test_assert(!emulator_session_test_captured[j].key && emulator_session_test_captured[j].scalar == text.scalar);
    }
    emulator_session_test_reject_at = 1;
    emulator_session_test_dispatch(&queue, text, 1);
    emulator_session_test_reject_at = 0;
    text.scalar = 0;
    emulator_session_test_dispatch(&queue, text, 0);
    text.key = 'A';
    text.utf16 = 'A';
    emulator_session_test_dispatch(&queue, text, 3);
    lib_test_assert(queue.pressed_count == 1);
    kvm_types_input_event reset = { .type = KVM_TYPES_EVENT_INPUT_RESET, .origin = { 1, KVM_TYPES_INPUT_WINDOW } };
    lib_test_assert(emulator_session_dispatch_input(&queue, &reset,
        EMULATOR_SESSION_MACHINE_RUNNING, emulator_session_test_capture_key, LIB_NULL));
    lib_test_assert(emulator_session_test_attempts == 4 && !emulator_session_test_captured[3].pressed && !emulator_session_test_captured[3].utf16);
    text.pressed = LIB_FALSE;
    emulator_session_test_dispatch(&queue, text, 0);
}

typedef struct emulator_session_test_consumer {
    emulator_session_queue *queue;
    lib_base_sync_event *done;
    emulator_session_event event;
} emulator_session_test_consumer;

static void emulator_session_test_consume(void *context, const lib_base_sync_task *task)
{
    emulator_session_test_consumer *consumer = context;
    (void)task;
    lib_test_assert(emulator_session_queue_take(consumer->queue, LIB_TRUE, &consumer->event));
    lib_test_assert(lib_base_sync_event_signal(consumer->done) == LIB_STATUS_OK);
}

static void emulator_session_test_wake(emulator_session_queue *queue, lib_bool fault)
{
    emulator_session_test_consumer consumer = { .queue = queue };
    lib_base_sync_task *task;
    lib_size capacity = queue->capacity;
    if (fault) queue->capacity = 0u; /* Force growth failure even with no backlog. */
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &emulator_session_test_waiting) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &consumer.done) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_create(emulator_session_test_consume, &consumer, &task) == LIB_STATUS_OK);
    for (lib_u32 i = 0; i < 32u; ++i) {
        lib_test_assert(lib_base_sync_event_wait(emulator_session_test_waiting, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
        /* The consumer signals under this lock before atomically entering the wait. */
        lib_base_sync_mutex_lock(queue->lock);
        lib_base_sync_condition_notify(queue->available);
        lib_base_sync_mutex_unlock(queue->lock);
    }
    lib_test_assert(lib_base_sync_event_wait(emulator_session_test_waiting, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(emulator_session_queue_push_runtime_completed(queue, EMULATOR_SESSION_MACHINE_PAUSED, 7u) == !fault);
    lib_test_assert(lib_base_sync_event_wait(consumer.done, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_task_destroy(task) == LIB_STATUS_OK);
    lib_base_sync_event_destroy(consumer.done);
    lib_base_sync_event_destroy(emulator_session_test_waiting);
    emulator_session_test_waiting = LIB_NULL;
    queue->capacity = capacity;
    lib_test_assert(consumer.event.run_generation == 7u);
    if (fault) {
        lib_test_assert(consumer.event.kind == EMULATOR_SESSION_EVENT_QUEUE_DELIVERY_FAILED);
        lib_test_assert(consumer.event.value.queue_delivery_status == LIB_STATUS_NO_MEMORY);
    } else {
        lib_test_assert(consumer.event.kind == EMULATOR_SESSION_EVENT_RUNTIME_COMPLETED);
        lib_test_assert(consumer.event.value.runtime_state == EMULATOR_SESSION_MACHINE_PAUSED);
    }
}

int main(void)
{
    emulator_session_test_synthesis();
    emulator_session_queue storage = { 0 }, *queue = &storage;
    emulator_session_event event;
    kvm_types_input_event key = { 0 };
    lib_u32 i, round;
    for (i = 0u; i < 3u; ++i) {
        emulator_session_test_fail_mutex = i == 0u;
        emulator_session_test_fail_allocation = i == 1u;
        emulator_session_test_fail_condition = i == 2u;
        lib_test_assert(!emulator_session_queue_initialize(queue));
        lib_test_assert(queue->lock == LIB_NULL && queue->events == LIB_NULL && queue->available == LIB_NULL);
        lib_test_assert(emulator_session_test_blocks == 0u && emulator_session_test_mutexes == 0u && emulator_session_test_conditions == 0u);
        emulator_session_queue_dispose(queue);
    }
    emulator_session_test_fail_mutex = emulator_session_test_fail_allocation = emulator_session_test_fail_condition = 0;
    lib_test_assert(emulator_session_queue_initialize(queue));
    lib_test_assert(emulator_session_test_blocks == 1u && emulator_session_test_mutexes == 1u && emulator_session_test_conditions == 1u);
    emulator_session_test_fail_wait = 1;
    lib_test_assert(!emulator_session_queue_take(queue, LIB_TRUE, &event));
    lib_test_assert(!emulator_session_test_fail_wait);
    /* A different thread must be able to acquire the lock after a failed wait. */
    emulator_session_test_wake(queue, LIB_TRUE);
    emulator_session_test_wake(queue, LIB_FALSE);
    lib_test_assert(emulator_session_queue_push_runtime_completed(queue,
        EMULATOR_SESSION_MACHINE_STOPPED, 8u));
    lib_test_assert(emulator_session_queue_take(queue, LIB_FALSE, &event));
    lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_RUNTIME_COMPLETED && event.run_generation == 8u);
    lib_test_assert(!emulator_session_queue_take(queue, LIB_FALSE, &event));
    for (round = 0u; round < 2u; ++round) {
        for (i = 0u; i < 64u; ++i)
            lib_test_assert(emulator_session_queue_push_frame_completed(queue, i + 1u));
        emulator_session_test_fail_allocation = 1;
        /* Reverse arrival order still retains the original class priority. */
        lib_test_assert(!emulator_session_queue_push_runtime_completed(queue,
            EMULATOR_SESSION_MACHINE_PAUSED, 20u + round));
        lib_test_assert(!emulator_session_queue_push_console_failed(queue));
        key.origin = (kvm_types_input_origin){ 100u + round, KVM_TYPES_INPUT_CONSOLE };
        lib_test_assert(!emulator_session_queue_push_kvm_for_run(queue, &key, 30u + round));
        key.origin.identity = 999u;
        lib_test_assert(!emulator_session_queue_push_kvm_for_run(queue, &key, 999u));
        for (i = 0u; i < 64u; ++i) {
            lib_test_assert(emulator_session_queue_take(queue, LIB_FALSE, &event));
            lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_FRAME_COMPLETED);
            lib_test_assert(event.run_generation == i + 1u);
            if (round) lib_test_assert(emulator_session_queue_push_frame_completed(queue, 65u + i));
            if (round && i == 31u) lib_test_assert(!emulator_session_queue_push_console_failed(queue));
        }
        if (round) {
            /* Grow the wrapped FIFO while both delivery faults are pending. */
            lib_test_assert(queue->first != 0u && queue->count == queue->capacity);
            emulator_session_test_fail_allocation = 0;
            lib_test_assert(emulator_session_queue_push_frame_completed(queue, 129u));
        }
        lib_test_assert(emulator_session_queue_take(queue, LIB_FALSE, &event));
        lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_KVM_DELIVERY_FAILED);
        lib_test_assert(event.run_generation == 30u + round);
        lib_test_assert(event.value.delivery_failure.source_identity == 100u + round);
        lib_test_assert(event.value.delivery_failure.status == LIB_STATUS_NO_MEMORY);
        lib_test_assert(emulator_session_queue_take(queue, LIB_FALSE, &event));
        lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_QUEUE_DELIVERY_FAILED);
        lib_test_assert(event.run_generation == 20u + round);
        lib_test_assert(event.value.queue_delivery_status == LIB_STATUS_NO_MEMORY);
        if (round) {
            for (i = 0u; i < 65u; ++i) {
                lib_test_assert(emulator_session_queue_take(queue, LIB_FALSE, &event));
                lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_FRAME_COMPLETED &&
                    event.run_generation == 65u + i);
            }
        }
        lib_test_assert(!emulator_session_queue_take(queue, LIB_FALSE, &event));
        emulator_session_test_fail_allocation = 0;
    }
    lib_test_assert(emulator_session_queue_push_console_failed(queue));
    lib_test_assert(emulator_session_queue_take(queue, LIB_FALSE, &event));
    lib_test_assert(event.kind == EMULATOR_SESSION_EVENT_CONSOLE_FAILED);
    emulator_session_queue_dispose(queue);
    lib_test_assert(emulator_session_test_blocks == 0u && emulator_session_test_mutexes == 0u && emulator_session_test_conditions == 0u);
    lib_test_assert(emulator_session_queue_initialize(queue));
    lib_test_assert(!emulator_session_queue_take(queue, LIB_FALSE, &event));
    emulator_session_queue_dispose(queue);
    lib_test_assert(emulator_session_test_blocks == 0u && emulator_session_test_mutexes == 0u && emulator_session_test_conditions == 0u);
    return 0;
}
