#include "lib/types/test_interface.h"
#include "emulator/machine/input_queue.h"
#include "emulator/machine/machine_interface.h"
#include "lib/types/atomic_interface.h"

typedef struct emulator_machine_test_handoff_probe {
    emulator_machine *machine;
    emulator_machine_executor_callback callback;
    void *context;
    lib_base_sync_event *advance, *stop, *running, *paused, *cut;
    lib_u32 delivered;
    lib_atomic_i32 debug_stop, wakes;
} emulator_machine_test_handoff_probe;

static void emulator_machine_test_handoff_wait(lib_base_sync_event *event)
{ lib_test_assert(lib_base_sync_event_wait(event, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED); }
static void emulator_machine_test_handoff_signal(lib_base_sync_event *event)
{ lib_test_assert(lib_base_sync_event_signal(event) == LIB_STATUS_OK); }
static lib_bool emulator_machine_test_handoff_reset(void *opaque)
{ (void)opaque; return LIB_TRUE; }
static void emulator_machine_test_handoff_stop(void *opaque)
{ emulator_machine_test_handoff_signal(((emulator_machine_test_handoff_probe *)opaque)->stop); }
static void emulator_machine_test_handoff_wake(void *opaque)
{
    (void)lib_atomic_i32_fetch_add_explicit(&((emulator_machine_test_handoff_probe *)opaque)->wakes, 1,
        LIB_MEMORY_ORDER_SEQ_CST);
    /* Test controls safe-point arrival, not elapsed time. */
}
static void emulator_machine_test_handoff_heartbeat(void *opaque, lib_bool enabled)
{ (void)opaque; (void)enabled; }
static void emulator_machine_test_handoff_callback(void *opaque, emulator_machine_executor_callback callback, void *context)
{ emulator_machine_test_handoff_probe *p = opaque; p->callback = callback; p->context = context; }
static lib_bool emulator_machine_test_handoff_debug(void *opaque)
{ return lib_atomic_i32_exchange_explicit(&((emulator_machine_test_handoff_probe *)opaque)->debug_stop, 0,
    LIB_MEMORY_ORDER_SEQ_CST) != 0; }
static lib_bool emulator_machine_test_handoff_run(void *opaque)
{
    emulator_machine_test_handoff_probe *p = opaque;
    lib_base_sync_event *events[] = { p->stop, p->advance };
    for (;;) {
        lib_u32 index;
        lib_test_assert(lib_base_sync_wait_any(events, 2u, LIB_NULL, 5000u, &index) == LIB_BASE_SYNC_WAIT_SIGNALED);
        if (index == 0u) return LIB_TRUE;
        lib_test_assert(lib_base_sync_event_reset(p->advance) == LIB_STATUS_OK);
        p->callback(p->context);
        emulator_machine_test_handoff_signal(p->cut);
    }
}
static void emulator_machine_test_handoff_input(void *opaque, const kvm_types_input_event *event)
{
    emulator_machine_test_handoff_probe *p = opaque;
    lib_test_assert(event->data.key.key == p->delivered);
    lib_test_assert(event->data.key.pressed == (p->delivered % 2u == 0u));
    ++p->delivered;
}
static lib_status emulator_machine_test_handoff_frame(void *opaque, kvm_types_window_frame_storage *frame,
    lib_bool *out_produced)
{ (void)opaque; (void)frame; *out_produced = LIB_FALSE; return LIB_STATUS_OK; }
static lib_status emulator_machine_test_capture(void *context, lib_u32 generation,
    kvm_types_frame_fill fill, void *source, const kvm_types_window_frame **out_published)
{
    kvm_types_window_frame_storage frame = { 0 };
    lib_bool produced;
    (void)context;
    (void)generation;
    *out_published = LIB_NULL;
    return fill(source, &frame, &produced);
}
static void emulator_machine_test_invalidate(void *context)
{ (void)context; }
static void emulator_machine_test_handoff_state(void *opaque, emulator_machine_state state, lib_u32 generation)
{
    emulator_machine_test_handoff_probe *p = opaque;
    (void)generation;
    if (state == EMULATOR_MACHINE_PAUSED) {
        emulator_machine_test_handoff_signal(p->paused);
    } else if (state == EMULATOR_MACHINE_RUNNING) emulator_machine_test_handoff_signal(p->running);
}
static void emulator_machine_test_check_input_handoff(lib_bool debug)
{
    emulator_machine_test_handoff_probe p = { 0 };
    const kvm_types_frame_output output = {
        .capture = emulator_machine_test_capture, .invalidate = emulator_machine_test_invalidate
    };
    lib_base_sync_event **events[] = { &p.advance, &p.stop, &p.running, &p.paused, &p.cut };
    emulator_machine_driver driver = { .context = &p, .reset = emulator_machine_test_handoff_reset,
        .run = emulator_machine_test_handoff_run, .request_stop = emulator_machine_test_handoff_stop, .request_wake = emulator_machine_test_handoff_wake,
        .set_heartbeat = emulator_machine_test_handoff_heartbeat, .set_executor_callback = emulator_machine_test_handoff_callback,
        .deliver_input = emulator_machine_test_handoff_input, .copy_frame = emulator_machine_test_handoff_frame, .take_debug_stop = emulator_machine_test_handoff_debug };
    kvm_types_input_event event = { .type = KVM_TYPES_EVENT_KEY };
    for (lib_size i = 0; i < 5u; ++i)
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, events[i]) == LIB_STATUS_OK);
    lib_atomic_i32_initialize(&p.debug_stop, 0);
    lib_atomic_i32_initialize(&p.wakes, 0);
    lib_test_assert(emulator_machine_create(&driver, output, &p.machine) == LIB_STATUS_OK);
    emulator_machine_set_state_sink(p.machine, emulator_machine_test_handoff_state, &p);
    lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(emulator_machine_start(p.machine));
    emulator_machine_test_handoff_wait(p.running);
    for (lib_u32 i = 0; i < 255u; ++i) {
        event.data.key.key = i; event.data.key.pressed = i % 2u == 0u;
        lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_OK);
    }
    lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_LIMIT_EXCEEDED);
    if (debug) lib_atomic_i32_store_explicit(&p.debug_stop, 1, LIB_MEMORY_ORDER_SEQ_CST);
    else lib_test_assert(emulator_machine_pause(p.machine));
    emulator_machine_test_handoff_signal(p.advance);
    emulator_machine_test_handoff_wait(p.paused);
    lib_test_assert(p.delivered == 0u);
    lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_base_sync_event_reset(p.running) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_reset(p.paused) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_resume(p.machine));
    emulator_machine_test_handoff_wait(p.running);
    emulator_machine_test_handoff_wait(p.cut); /* The paused callback returned without delivery. */
    lib_test_assert(p.delivered == 0u);
    lib_test_assert(lib_atomic_i32_load_explicit(&p.wakes, LIB_MEMORY_ORDER_SEQ_CST) == 256);
    lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_LIMIT_EXCEEDED);
    for (lib_u32 i = 0u; i < 256u; ++i) {
        lib_test_assert(lib_base_sync_event_reset(p.cut) == LIB_STATUS_OK);
        emulator_machine_test_handoff_signal(p.advance);
        emulator_machine_test_handoff_wait(p.cut);
        lib_test_assert(p.delivered == i + 1u);
        if (i == 0u) {
            /* New input joins behind the retained prefix; no replay or burst. */
            event.data.key.key = 255u; event.data.key.pressed = LIB_FALSE;
            lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_OK);
        }
    }
    lib_test_assert(emulator_machine_pause(p.machine));
    emulator_machine_test_handoff_signal(p.advance);
    emulator_machine_test_handoff_wait(p.paused);
    lib_test_assert(p.delivered == 256u);
    lib_test_assert(emulator_machine_destroy(p.machine) == LIB_STATUS_OK);
    for (lib_size i = 0; i < 5u; ++i) lib_base_sync_event_destroy(*events[i]);
}

int main(void)
{
    emulator_machine_input_queue storage = {0}, *input = &storage;
    kvm_types_input_event key = {0}, copied = {0};
    lib_u32 i;
    lib_test_assert(emulator_machine_input_queue_initialize(input) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_input_queue_push(input, &key) == LIB_STATUS_INVALID_STATE);
    emulator_machine_input_queue_admit(input, LIB_TRUE);
    key.type = KVM_TYPES_EVENT_KEY;
    for (i = 0; i < 255u; ++i) {
        key.origin = (kvm_types_input_origin){ i + 1u, KVM_TYPES_INPUT_WINDOW };
        lib_test_assert(emulator_machine_input_queue_push(input, &key) == LIB_STATUS_OK);
    }
    lib_test_assert(emulator_machine_input_queue_push(input, &key) == LIB_STATUS_LIMIT_EXCEEDED);
    emulator_machine_input_queue_admit(input, LIB_FALSE);
    lib_test_assert(emulator_machine_input_queue_push(input, &key) == LIB_STATUS_INVALID_STATE);
    for (i = 0; i < 255u; ++i) {
        lib_test_assert(emulator_machine_input_queue_pop(input, &copied));
        lib_test_assert(copied.origin.identity == i + 1u && copied.origin.source == KVM_TYPES_INPUT_WINDOW);
    }
    lib_test_assert(!emulator_machine_input_queue_pending(input));
    emulator_machine_input_queue_admit(input, LIB_TRUE);
    lib_test_assert(emulator_machine_input_queue_push(input, &key) == LIB_STATUS_OK);
    emulator_machine_input_queue_clear(input);
    lib_test_assert(emulator_machine_input_queue_push(input, &key) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(!emulator_machine_input_queue_pop(input, &copied));
    emulator_machine_input_queue_dispose(input);
    emulator_machine_test_check_input_handoff(LIB_FALSE);
    emulator_machine_test_check_input_handoff(LIB_TRUE);

    return 0;
}
