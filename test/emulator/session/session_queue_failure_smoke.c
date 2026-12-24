#include "lib/base/keyboard_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "emulator/session/event_queue.h"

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
static lib_u8 layout_modifiers;
static lib_bool map_scalar(lib_u32 scalar, lib_key_event *out)
{
    if (scalar != 'a') return LIB_FALSE;
    *out = (lib_key_event){ .key = 'A', .scan_code = 0x1e, .modifiers = layout_modifiers };
    return LIB_TRUE;
}
#define base_keyboard_map_scalar map_scalar
#include "emulator/session/event_queue.c"
#undef base_keyboard_map_scalar

static lib_key_event captured[24];
static lib_u32 attempts, reject_at;
static lib_bool capture_key(void *context, const kvm_input_event *event)
{
    (void)context;
    lib_test_assert(event->type == KVM_EVENT_KEY && event->origin.identity == 1u &&
        event->origin.source == KVM_INPUT_WINDOW);
    lib_test_assert(attempts < 24 && event->data.key.repeat_count == 1);
    captured[attempts++] = event->data.key;
    return attempts != reject_at;
}

static void dispatch(emulator_session_queue *queue, lib_key_event key, lib_u32 expected)
{
    kvm_input_event event = { .type = KVM_EVENT_KEY, .origin = { 1, KVM_INPUT_WINDOW }, .data.key = key };
    attempts = 0;
    lib_test_assert(emulator_session_dispatch_input(queue, &event, EMULATOR_SESSION_MACHINE_RUNNING,
        capture_key, LIB_NULL) == (reject_at == 0));
    lib_test_assert(attempts == expected);
}

static void check_held_chords(emulator_session_queue *queue, lib_key_event text)
{
    layout_modifiers = 7;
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
            dispatch(queue, keys[i], 1);
            keys[count++] = keys[i];
        }
        /* Each held key removes a make/break pair, except a held trigger still repeats. */
        lib_u32 strokes = 2 * (4 - count) + ((held >> 3) & 1u);
        lib_test_assert(queue->pressed_count == count);
        dispatch(queue, text, text.repeat_count * strokes);
        lib_test_assert(queue->pressed_count == count);
        for (lib_u32 i = 0; i < count; ++i) {
            for (lib_u32 j = 0; j < attempts; ++j)
                if (captured[j].key == keys[i].key) lib_test_assert(keys[i].key == 'A' && captured[j].pressed);
        }
        for (lib_u32 i = 0; i < count; ++i) {
            keys[i].pressed = LIB_FALSE;
            dispatch(queue, keys[i], 1);
        }
        lib_test_assert(queue->pressed_count == 0);
    }
}

static void synthesis(void)
{
    emulator_session_queue queue = { 0 };
    lib_key_event text = { .pressed = LIB_TRUE, .scalar = 'a', .repeat_count = 3 };
    for (layout_modifiers = 0; layout_modifiers < 8; ++layout_modifiers) {
        lib_u32 modifiers = 0;
        for (lib_u32 i = 0; i < 3; ++i) if (layout_modifiers & (1u << i)) ++modifiers;
        dispatch(&queue, text, 3 * (2 * modifiers + 2));
        lib_test_assert(captured[modifiers].key == 'A' &&
            captured[modifiers].modifiers == layout_modifiers);
        for (lib_u32 i = 0; i <= modifiers; ++i) {
            lib_key_event release_key = captured[2 * modifiers + 1 - i];
            lib_test_assert(captured[i].pressed && !release_key.pressed);
            lib_test_assert(captured[i].key == release_key.key);
        }
    }
    check_held_chords(&queue, text);
    layout_modifiers = LIB_KEY_MODIFIER_SHIFT;
    for (reject_at = 1; reject_at <= 4; ++reject_at)
        dispatch(&queue, text, reject_at);
    reject_at = 0;
    const lib_u32 scalars[] = { 0x1f600, 0x4e00, '<' };
    for (lib_size i = 0; i < 3; ++i) {
        text.scalar = scalars[i];
        dispatch(&queue, text, 3);
        for (lib_u32 j = 0; j < attempts; ++j)
            lib_test_assert(!captured[j].key && captured[j].scalar == text.scalar);
    }
    reject_at = 1;
    dispatch(&queue, text, 1);
    reject_at = 0;
    text.scalar = 0;
    dispatch(&queue, text, 0);
    text.key = 'A';
    text.utf16 = 'A';
    dispatch(&queue, text, 3);
    lib_test_assert(queue.pressed_count == 1);
    kvm_input_event reset = { .type = KVM_EVENT_INPUT_RESET, .origin = { 1, KVM_INPUT_WINDOW } };
    lib_test_assert(emulator_session_dispatch_input(&queue, &reset,
        EMULATOR_SESSION_MACHINE_RUNNING, capture_key, LIB_NULL));
    lib_test_assert(attempts == 4 && !captured[3].pressed && !captured[3].utf16);
    text.pressed = LIB_FALSE;
    dispatch(&queue, text, 0);
}

int main(void)
{
    synthesis();
    emulator_session_queue storage = { 0 }, *queue = &storage;
    emulator_session_event event;
    kvm_input_event key = { 0 };
    lib_u32 i, round;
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
        key.origin = (kvm_input_origin){ 100u + round, KVM_INPUT_CONSOLE };
        lib_test_assert(!emulator_session_queue_push_kvm_for_run(queue, &key, 30u + round));
        key.origin.identity = 999u;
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
