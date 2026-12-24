#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "kvm/base/publisher_interface.h"
#include "kvm/base/window_frame_interface.h"
#include "lib/types/atomic_interface.h"
#include "machine_fixture.h"
#include "lib/base/sync_interface.h"

typedef struct emulator_product_test_handoff_probe {
    emulator_machine *machine;
    emulator_machine_executor_callback callback;
    void *context;
    lib_base_sync_event *advance, *stop, *running, *paused, *cut;
    lib_u32 delivered;
    lib_atomic_i32 debug_stop, wakes;
} emulator_product_test_handoff_probe;

static void emulator_product_test_handoff_wait(lib_base_sync_event *event)
{ lib_test_assert(lib_base_sync_event_wait(event, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED); }
static void emulator_product_test_handoff_signal(lib_base_sync_event *event)
{ lib_test_assert(lib_base_sync_event_signal(event) == LIB_STATUS_OK); }
static lib_bool emulator_product_test_handoff_reset(void *opaque)
{ (void)opaque; return LIB_TRUE; }
static void emulator_product_test_handoff_stop(void *opaque)
{ emulator_product_test_handoff_signal(((emulator_product_test_handoff_probe *)opaque)->stop); }
static void emulator_product_test_handoff_wake(void *opaque)
{
    (void)lib_atomic_i32_fetch_add_explicit(&((emulator_product_test_handoff_probe *)opaque)->wakes, 1,
        LIB_MEMORY_ORDER_SEQ_CST);
    /* Test controls safe-point arrival, not elapsed time. */
}
static void emulator_product_test_handoff_heartbeat(void *opaque, lib_bool enabled)
{ (void)opaque; (void)enabled; }
static void emulator_product_test_handoff_callback(void *opaque, emulator_machine_executor_callback callback, void *context)
{ emulator_product_test_handoff_probe *p = opaque; p->callback = callback; p->context = context; }
static lib_bool emulator_product_test_handoff_debug(void *opaque)
{ return lib_atomic_i32_exchange_explicit(&((emulator_product_test_handoff_probe *)opaque)->debug_stop, 0,
    LIB_MEMORY_ORDER_SEQ_CST) != 0; }
static lib_bool emulator_product_test_handoff_run(void *opaque)
{
    emulator_product_test_handoff_probe *p = opaque;
    lib_base_sync_event *events[] = { p->stop, p->advance };
    for (;;) {
        lib_u32 index;
        lib_test_assert(lib_base_sync_wait_any(events, 2u, LIB_NULL, 5000u, &index) == LIB_BASE_SYNC_WAIT_SIGNALED);
        if (index == 0u) return LIB_TRUE;
        lib_test_assert(lib_base_sync_event_reset(p->advance) == LIB_STATUS_OK);
        p->callback(p->context);
        emulator_product_test_handoff_signal(p->cut);
    }
}
static void emulator_product_test_handoff_input(void *opaque, const kvm_types_input_event *event)
{
    emulator_product_test_handoff_probe *p = opaque;
    lib_test_assert(event->data.key.key == p->delivered);
    lib_test_assert(event->data.key.pressed == (p->delivered % 2u == 0u));
    ++p->delivered;
}
static lib_status emulator_product_test_handoff_frame(void *opaque, kvm_types_window_frame_storage *frame,
    lib_bool *produced)
{ (void)opaque; (void)frame; *produced = LIB_FALSE; return LIB_STATUS_OK; }
static void emulator_product_test_handoff_state(void *opaque, emulator_machine_state state, lib_u32 generation)
{
    emulator_product_test_handoff_probe *p = opaque;
    (void)generation;
    if (state == EMULATOR_MACHINE_PAUSED) {
        emulator_product_test_handoff_signal(p->paused);
    } else if (state == EMULATOR_MACHINE_RUNNING) emulator_product_test_handoff_signal(p->running);
}
static void emulator_product_test_check_input_handoff(lib_bool debug)
{
    kvm_base_publisher publisher;
    emulator_product_test_handoff_probe p = { 0 };
    lib_base_sync_event **events[] = { &p.advance, &p.stop, &p.running, &p.paused, &p.cut };
    emulator_machine_driver driver = { .context = &p, .reset = emulator_product_test_handoff_reset,
        .run = emulator_product_test_handoff_run, .request_stop = emulator_product_test_handoff_stop, .request_wake = emulator_product_test_handoff_wake,
        .set_heartbeat = emulator_product_test_handoff_heartbeat, .set_executor_callback = emulator_product_test_handoff_callback,
        .deliver_input = emulator_product_test_handoff_input, .copy_frame = emulator_product_test_handoff_frame, .take_debug_stop = emulator_product_test_handoff_debug };
    kvm_types_input_event event = { .type = KVM_TYPES_EVENT_KEY };
    for (lib_size i = 0; i < 5u; ++i)
        lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, events[i]) == LIB_STATUS_OK);
    lib_atomic_i32_initialize(&p.debug_stop, 0);
    lib_atomic_i32_initialize(&p.wakes, 0);
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &p.machine) == LIB_STATUS_OK);
    emulator_machine_set_state_sink(p.machine, emulator_product_test_handoff_state, &p);
    lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(emulator_machine_start(p.machine));
    emulator_product_test_handoff_wait(p.running);
    for (lib_u32 i = 0; i < 255u; ++i) {
        event.data.key.key = i; event.data.key.pressed = i % 2u == 0u;
        lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_OK);
    }
    lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_LIMIT_EXCEEDED);
    if (debug) lib_atomic_i32_store_explicit(&p.debug_stop, 1, LIB_MEMORY_ORDER_SEQ_CST);
    else lib_test_assert(emulator_machine_pause(p.machine));
    emulator_product_test_handoff_signal(p.advance);
    emulator_product_test_handoff_wait(p.paused);
    lib_test_assert(p.delivered == 0u);
    lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(lib_base_sync_event_reset(p.running) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_reset(p.paused) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_resume(p.machine));
    emulator_product_test_handoff_wait(p.running);
    emulator_product_test_handoff_wait(p.cut); /* The paused callback returned without delivery. */
    lib_test_assert(p.delivered == 0u);
    lib_test_assert(lib_atomic_i32_load_explicit(&p.wakes, LIB_MEMORY_ORDER_SEQ_CST) == 256);
    lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_LIMIT_EXCEEDED);
    for (lib_u32 i = 0u; i < 256u; ++i) {
        lib_test_assert(lib_base_sync_event_reset(p.cut) == LIB_STATUS_OK);
        emulator_product_test_handoff_signal(p.advance);
        emulator_product_test_handoff_wait(p.cut);
        lib_test_assert(p.delivered == i + 1u);
        if (i == 0u) {
            /* New input joins behind the retained prefix; no replay or burst. */
            event.data.key.key = 255u; event.data.key.pressed = LIB_FALSE;
            lib_test_assert(emulator_machine_enqueue_input(p.machine, &event) == LIB_STATUS_OK);
        }
    }
    lib_test_assert(emulator_machine_pause(p.machine));
    emulator_product_test_handoff_signal(p.advance);
    emulator_product_test_handoff_wait(p.paused);
    lib_test_assert(p.delivered == 256u);
    lib_test_assert(emulator_machine_destroy(p.machine) == LIB_STATUS_OK);
    kvm_base_publisher_dispose(&publisher);
    for (lib_size i = 0; i < 5u; ++i) lib_base_sync_event_destroy(*events[i]);
}


typedef struct emulator_product_test_state_transfer {
    lib_u8 byte;
    lib_atomic_i32 calls;
} emulator_product_test_state_transfer;

static lib_status emulator_product_test_state_write(void *opaque, const lib_u8 *bytes,
    lib_size byte_count)
{
    emulator_product_test_state_transfer *transfer = (emulator_product_test_state_transfer *)opaque;
    if (transfer == LIB_NULL || bytes == LIB_NULL || byte_count != 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    transfer->byte = bytes[0];
    lib_atomic_i32_fetch_add_explicit(&transfer->calls, 1, LIB_MEMORY_ORDER_SEQ_CST);
    return LIB_STATUS_OK;
}

static lib_status emulator_product_test_state_read(void *opaque, lib_u8 *bytes, lib_size byte_count)
{
    emulator_product_test_state_transfer *transfer = (emulator_product_test_state_transfer *)opaque;
    if (transfer == LIB_NULL || bytes == LIB_NULL || byte_count != 1u)
        return LIB_STATUS_INVALID_ARGUMENT;
    bytes[0] = transfer->byte;
    lib_atomic_i32_fetch_add_explicit(&transfer->calls, 1, LIB_MEMORY_ORDER_SEQ_CST);
    return LIB_STATUS_OK;
}
/* Deliberately not an architecture protocol: the executor returns token + 1. */
static lib_status emulator_product_test_execute_token(void *context, const void *bytes, lib_size size,
    void *response, lib_size capacity, lib_size *response_size)
{
    lib_u32 token;
    (void)context;
    lib_test_assert(size == sizeof(token) && capacity == sizeof(token));
    lib_memory_copy(&token, bytes, sizeof(token));
    ++token;
    lib_memory_copy(response, &token, sizeof(token));
    *response_size = sizeof(token);
    return LIB_STATUS_OK;
}

typedef struct emulator_product_test_shutdown_probe {
    emulator_machine *machine;
    lib_base_sync_event *done;
} emulator_product_test_shutdown_probe;

static void emulator_product_test_shutdown_machine(void *opaque, const lib_base_sync_task *task)
{
    emulator_product_test_shutdown_probe *probe = opaque;
    (void)task;
    lib_test_assert(emulator_machine_shutdown(probe->machine) == LIB_STATUS_OK);
    emulator_product_test_handoff_signal(probe->done);
}

/* A blocked final callback prevents shutdown completion; release it before
 * joining the helper. No timing sleep guesses at worker quiescence. */
static void emulator_product_test_shutdown_active(emulator_machine *machine, emulator_product_test_machine_fake *fake)
{
    lib_base_sync_task *thread;
    emulator_product_test_shutdown_probe probe = { .machine = machine };
    lib_i32 notifications;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &fake->callback_entered) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &fake->callback_release) == LIB_STATUS_OK);
    lib_test_assert(fake->callback_entered && fake->callback_release);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.done) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_create(emulator_product_test_shutdown_machine, &probe, &thread) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(fake->callback_entered, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_wait(probe.done, 0u) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_base_sync_event_signal(fake->callback_release);
    emulator_product_test_handoff_wait(probe.done);
    lib_test_assert(lib_base_sync_task_destroy(thread) == LIB_STATUS_OK);
    lib_test_assert(fake->callback == LIB_NULL && fake->callback_context == LIB_NULL);
    notifications = fake->notifications;
    lib_test_assert(!emulator_machine_start(machine));
    lib_test_assert(!emulator_machine_reset(machine));
    lib_test_assert(!emulator_machine_set_removable_media(machine, LIB_NULL,
        LIB_STORAGE_MEDIUM_OVERLAY));
    emulator_machine_shutdown(machine);
    emulator_machine_destroy(machine);
    lib_test_assert(fake->notifications == notifications);
    lib_base_sync_event_destroy(probe.done);
    lib_base_sync_event_destroy(fake->callback_entered); lib_base_sync_event_destroy(fake->callback_release);
    fake->callback_entered = fake->callback_release = LIB_NULL;
}

int main(void)
{
    kvm_base_publisher publisher;
    emulator_product_test_check_input_handoff(LIB_FALSE);
    emulator_product_test_check_input_handoff(LIB_TRUE);
    emulator_product_test_machine_fake fake = { 0 };
    emulator_machine_driver driver = { 0 };
    emulator_machine *machine = LIB_NULL;
    kvm_types_input_event input = { 0 };
    static kvm_types_window_frame_storage frame;
    lib_memory_set(&frame, 0, sizeof(frame));
    lib_u32 generation = 0u;
    emulator_machine_debug_lease lease = { 0 };
    lib_u32 token = 0x1234u, debug_result = 0u;
    lib_size response_size = 0u;
    emulator_product_test_state_transfer transfer = { 0 };

    emulator_product_test_machine_fake_initialize(&fake, &driver);
    fake.debug = emulator_product_test_execute_token;
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &machine) == LIB_STATUS_OK);
    lib_u32 published_sequence = 77u;
    lib_bool graphics = LIB_TRUE;
    lib_test_assert(!kvm_base_publisher_read_presentation(LIB_NULL, 0u, &published_sequence, &graphics));
    lib_test_assert(!kvm_base_publisher_read_presentation(&publisher, emulator_machine_run_generation(machine),
        &published_sequence, &graphics));
    lib_test_assert(published_sequence == 77u && graphics);
    lib_test_assert(kvm_base_window_frame_prepare_text(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    frame.frame.sequence = 77u;
    lib_test_assert(!kvm_base_publisher_copy_published_frame(&publisher,
        emulator_machine_run_generation(machine), &frame));
    lib_test_assert(frame.frame.text != LIB_NULL && frame.frame.sequence == 77u);
    emulator_machine_set_state_sink(machine, emulator_product_test_machine_fake_note_state, &fake);
    emulator_machine_set_frame_sink(machine, emulator_product_test_machine_fake_note_frame, &fake);
    lib_test_assert(emulator_machine_start(machine));
    lib_test_assert(lib_base_sync_event_wait(fake.running, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_wait(fake.frame, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_atomic_i32_load_explicit(&fake.resets, LIB_MEMORY_ORDER_SEQ_CST) == 1);
    generation = emulator_machine_run_generation(machine);
    lib_test_assert(kvm_base_publisher_read_presentation(&publisher, generation, &published_sequence, &graphics));
    lib_test_assert(published_sequence != 0u && !graphics);
    kvm_base_window_frame_release(&frame);
    lib_test_assert(kvm_base_publisher_copy_published_frame(&publisher, generation, &frame));
    lib_test_assert(frame.frame.text != LIB_NULL && generation == emulator_machine_run_generation(machine));
    lib_test_assert(!frame.frame.graphics);
    {
        lib_u32 sequence = frame.frame.sequence;
        lib_test_assert(!kvm_base_publisher_copy_published_frame(&publisher, generation + 1u, &frame));
        lib_test_assert(frame.frame.text != LIB_NULL && frame.frame.sequence == sequence);
    }
    input.type = KVM_TYPES_EVENT_KEY;
    input.data.key.pressed = LIB_TRUE;
    lib_test_assert(emulator_machine_enqueue_input(machine, &input) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(fake.input, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_atomic_i32_load_explicit(&fake.inputs, LIB_MEMORY_ORDER_SEQ_CST) == 1);
    fake.state_byte = 0x5au;
    /* A pending ordinary pause must not complete a save before its result. */
    fake.defer_state_read = 1;
    lib_test_assert(emulator_machine_pause(machine));
    lib_test_assert(emulator_machine_read_state(machine,
        &(emulator_machine_state_writer) { emulator_product_test_state_write, &transfer }) == LIB_STATUS_OK);
    lib_test_assert(transfer.byte == 0x5au && lib_atomic_i32_load_explicit(&transfer.calls, LIB_MEMORY_ORDER_SEQ_CST) == 1 && lib_atomic_i32_load_explicit(&fake.state_reads, LIB_MEMORY_ORDER_SEQ_CST) == 1);
    lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_PAUSED);
    lib_test_assert(emulator_machine_set_removable_media(machine, "Mixed-Case.img",
        LIB_STORAGE_MEDIUM_DIRECT));
    lib_test_assert(fake.media_calls == 1 && fake.media_mode == LIB_STORAGE_MEDIUM_DIRECT &&
        !lib_text_compare(fake.media_path, "Mixed-Case.img"));
    lib_test_assert(emulator_machine_set_removable_media(machine, "ReadOnly.img",
        LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(fake.media_calls == 2 && fake.media_mode == LIB_STORAGE_MEDIUM_READONLY &&
        !lib_text_compare(fake.media_path, "ReadOnly.img"));
    lib_test_assert(emulator_machine_set_removable_media(machine, "Overlay.img",
        LIB_STORAGE_MEDIUM_OVERLAY));
    lib_test_assert(fake.media_calls == 3 && fake.media_mode == LIB_STORAGE_MEDIUM_OVERLAY &&
        !lib_text_compare(fake.media_path, "Overlay.img"));
    lib_test_assert(emulator_machine_set_removable_media(machine, LIB_NULL,
        LIB_STORAGE_MEDIUM_OVERLAY));
    lib_test_assert(fake.media_calls == 4 && fake.media_mode == LIB_STORAGE_MEDIUM_OVERLAY &&
        fake.media_path[0] == '\0');
    fake.defer_state_read = 1;
    {
        lib_i32 running = fake.running_notifications;
        lib_i32 paused = fake.paused_notifications;
        lib_test_assert(emulator_machine_read_state(machine,
            &(emulator_machine_state_writer) { emulator_product_test_state_write, &transfer }) ==
            LIB_STATUS_OK);
        lib_test_assert(transfer.byte == 0x5au && lib_atomic_i32_load_explicit(&transfer.calls, LIB_MEMORY_ORDER_SEQ_CST) == 2 && lib_atomic_i32_load_explicit(&fake.state_reads, LIB_MEMORY_ORDER_SEQ_CST) == 2);
        lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_PAUSED);
        lib_test_assert(fake.running_notifications == running);
        lib_test_assert(fake.paused_notifications == paused);
    }
    lib_base_sync_event_reset(fake.running);
    lib_test_assert(emulator_machine_resume(machine));
    lib_test_assert(lib_base_sync_event_wait(fake.running, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_RUNNING);
    lib_base_sync_event_reset(fake.running);
    lib_test_assert(emulator_machine_reset(machine));
    lib_test_assert(lib_base_sync_event_wait(fake.reset_completed, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_atomic_i32_load_explicit(&fake.resets, LIB_MEMORY_ORDER_SEQ_CST) == 2);
    lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_PAUSED);
    /* Identical text is still the first publication of the reset run. */
    {
        lib_u32 sequence = frame.frame.sequence;
        lib_test_assert(kvm_base_publisher_copy_published_frame(&publisher,
            emulator_machine_run_generation(machine), &frame));
        lib_test_assert(frame.frame.text != LIB_NULL && !frame.frame.graphics &&
            frame.frame.sequence > sequence && frame.data.text->text_rows == 50u);
    }
    lib_test_assert(emulator_machine_debug_acquire(machine, &lease) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease,
        &token, sizeof(token), &debug_result, sizeof(debug_result),
        &response_size) == LIB_STATUS_OK);
    lib_test_assert(debug_result == token + 1u && response_size == sizeof(debug_result) &&
        lib_atomic_i32_load_explicit(&fake.debug_calls, LIB_MEMORY_ORDER_SEQ_CST) == 1);
    lib_test_assert(emulator_machine_resume(machine));
    lib_test_assert(emulator_machine_debug_execute_with_lease(machine, &lease,
        &token, sizeof(token), &debug_result, sizeof(debug_result),
        &response_size) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(response_size == 0u);
    lib_test_assert(lib_base_sync_event_wait(fake.running, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(emulator_machine_stop(machine));
    lib_test_assert(lib_base_sync_event_wait(fake.state_stopped, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_STOPPED);
    transfer.byte = 0xa5u;
    transfer.calls = 0;
    lib_test_assert(emulator_machine_write_state(machine,
        &(emulator_machine_state_reader) { emulator_product_test_state_read, &transfer }) == LIB_STATUS_OK);
    lib_test_assert(transfer.calls == 1 && fake.state_byte == 0xa5u &&
        lib_atomic_i32_load_explicit(&fake.state_writes, LIB_MEMORY_ORDER_SEQ_CST) == 1);
    lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_PAUSED);
    lib_test_assert(emulator_machine_write_state(machine,
        &(emulator_machine_state_reader) { emulator_product_test_state_read, &transfer }) ==
        LIB_STATUS_INVALID_STATE);
    {
        lib_u32 sequence = frame.frame.sequence;
        lib_test_assert(!kvm_base_publisher_copy_published_frame(&publisher, generation, &frame));
        lib_test_assert(frame.frame.text != LIB_NULL && frame.frame.sequence == sequence);
    }
    emulator_machine_shutdown(machine);
    emulator_machine_shutdown(machine);
    emulator_machine_destroy(machine);
    kvm_base_publisher_dispose(&publisher);
    /* A never-started worker uses the same terminal path. */
    lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
    lib_test_assert(emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &machine) == LIB_STATUS_OK);
    emulator_machine_shutdown(machine);
    lib_test_assert(!emulator_machine_start(machine));
    emulator_machine_destroy(machine);
    kvm_base_publisher_dispose(&publisher);
    for (lib_i32 paused = 0; paused != 2; ++paused) {
        lib_base_sync_event_reset(fake.running); lib_base_sync_event_reset(fake.reset_completed);
        lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
        lib_test_assert(emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &machine) == LIB_STATUS_OK);
        emulator_machine_set_state_sink(machine, emulator_product_test_machine_fake_note_state, &fake);
        emulator_machine_set_frame_sink(machine, emulator_product_test_machine_fake_note_frame, &fake);
        lib_test_assert(paused ? emulator_machine_reset(machine) : emulator_machine_start(machine));
        lib_test_assert(lib_base_sync_event_wait(paused ? fake.reset_completed : fake.running,
            5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
        emulator_product_test_shutdown_active(machine, &fake);
        kvm_base_publisher_dispose(&publisher);
    }
    emulator_machine_shutdown(LIB_NULL);
    /* Public synchronous calls must return after frame failure (before save
     * admission or restored pause) and after an armed save loses its executor. */
    for (lib_u32 scenario = 0; scenario < 3u; ++scenario) {
        lib_base_sync_event_reset(fake.running); lib_base_sync_event_reset(fake.frame);
        fake.fail_frame = fake.fail_run = fake.state_read_ready = 0;
        lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
        lib_test_assert(emulator_machine_create(&driver, kvm_base_publisher_output(&publisher), &machine) == LIB_STATUS_OK);
        emulator_machine_set_state_sink(machine, emulator_product_test_machine_fake_note_state, &fake);
        emulator_machine_set_frame_sink(machine, emulator_product_test_machine_fake_note_frame, &fake);
        lib_i32 paused = fake.paused_notifications;
        if (scenario < 2u) {
            lib_test_assert(emulator_machine_start(machine));
            lib_test_assert(lib_base_sync_event_wait(fake.running, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
            lib_test_assert(lib_base_sync_event_wait(fake.frame, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
            /* Frame notification precedes state servicing in the callback.
             * Finish that callback before arming a read-wake failure. */
            lib_test_assert(lib_base_sync_event_wait(fake.run_waiting, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
            if (scenario == 0u) fake.fail_on_read_wake = 1;
            else fake.fail_after_read_arm = 1;
            lib_test_assert(emulator_machine_read_state(machine,
                &(emulator_machine_state_writer) { emulator_product_test_state_write, &transfer }) ==
                LIB_STATUS_IO_ERROR);
        } else {
            fake.fail_frame = 1;
            lib_test_assert(emulator_machine_write_state(machine,
                &(emulator_machine_state_reader) { emulator_product_test_state_read, &transfer }) ==
                LIB_STATUS_IO_ERROR);
        }
        lib_test_assert(emulator_machine_state_get(machine) == EMULATOR_MACHINE_ERROR);
        lib_test_assert(fake.callback == LIB_NULL && fake.paused_notifications == paused);
        lib_test_assert(emulator_machine_destroy(machine) == LIB_STATUS_OK);
        kvm_base_publisher_dispose(&publisher);
    }
    emulator_product_test_machine_fake_dispose(&fake);
    kvm_base_window_frame_release(&frame);
    return 0;
}
