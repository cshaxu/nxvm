#include "../fixtures/console_frame_interface.h"
static kvm_base_frame_exchange *kvm_console_test_frames;
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/console/binding_interface.h"
#include "kvm/console/console_interface.h"
#include "lib/types/atomic_interface.h"
#include "kvm/console/console.h"

static lib_atomic_i32 kvm_console_test_fail_wake;
static lib_base_sync_event *kvm_console_test_frame_idle;
static lib_atomic_i32 kvm_console_test_idle_count;

static void kvm_console_test_observe_text_columns(void *opaque, const void *value)
{
    const kvm_types_text_frame *frame = value;
    lib_u32 *columns = opaque;
    *columns = frame->text_columns;
}

static lib_base_sync_wait_result (*kvm_console_test_real_wait_any)(lib_base_sync_event *const *events,
    lib_u32 count, const lib_base_sync_task *task, lib_u32 timeout, lib_u32 *index) =
    lib_base_sync_wait_any;

static lib_base_sync_wait_result kvm_console_test_retirement_wait_any(lib_base_sync_event *const *events,
    lib_u32 count, const lib_base_sync_task *task, lib_u32 timeout, lib_u32 *index)
{
    if (kvm_console_test_frame_idle) {
        lib_atomic_i32_fetch_add_explicit(&kvm_console_test_idle_count, 1, LIB_MEMORY_ORDER_RELEASE);
        lib_test_assert(lib_base_sync_event_signal(kvm_console_test_frame_idle) == LIB_STATUS_OK);
    }
    lib_base_sync_wait_result result = kvm_console_test_real_wait_any(events, count, task, timeout, index);
    return lib_atomic_i32_load_explicit(&kvm_console_test_fail_wake, LIB_MEMORY_ORDER_ACQUIRE) ?
        LIB_BASE_SYNC_WAIT_FAULT : result;
}
/* Compile the production worker; only its wait result is controllable. */
#define lib_base_sync_wait_any kvm_console_test_retirement_wait_any
#include "kvm/console/worker.c"
#undef lib_base_sync_wait_any

typedef struct kvm_console_test_retirement_probe {
    lib_base_sync_event *input_entered;
    lib_base_sync_event *release_input;
    lib_base_sync_event *input_done;
    lib_base_sync_event *retired;
    lib_base_sync_event *destroyed;
    kvm_types_input_event events[2];
    lib_atomic_i32 event_count;
    lib_atomic_i32 failures;
} kvm_console_test_retirement_probe;

typedef struct kvm_console_test_delivery_context {
    lib_console *console;
    lib_base_sync_event *done;
} kvm_console_test_delivery_context;

typedef struct kvm_console_test_destroy_context {
    kvm_console *console;
    lib_base_sync_event *done;
} kvm_console_test_destroy_context;

static lib_bool kvm_console_test_retirement_input(void *opaque, const kvm_types_input_event *event)
{
    kvm_console_test_retirement_probe *probe = (kvm_console_test_retirement_probe *)opaque;
    lib_i32 index;
    lib_test_assert(probe != LIB_NULL && event != LIB_NULL);
    index = lib_atomic_i32_fetch_add_explicit(&probe->event_count, 1, LIB_MEMORY_ORDER_RELAXED);
    lib_test_assert(index >= 0 && index < 2);
    probe->events[index] = *event;
    if (event->type == KVM_TYPES_EVENT_KEY) {
        lib_base_sync_event_signal(probe->input_entered);
        lib_test_assert(lib_base_sync_event_wait(probe->release_input, LIB_UINT32_MAX) == LIB_BASE_SYNC_WAIT_SIGNALED);
        lib_base_sync_event_signal(probe->input_done);
    } else {
        lib_test_assert(event->type == KVM_TYPES_EVENT_SOURCE_RETIRED);
        lib_base_sync_event_signal(probe->retired);
    }
    return LIB_TRUE;
}

static void kvm_console_test_retirement_failure(void *opaque, lib_u64 source_identity,
    lib_status status)
{
    kvm_console_test_retirement_probe *probe = opaque;
    lib_test_assert(source_identity != 0u && status == LIB_STATUS_IO_ERROR);
    lib_atomic_i32_fetch_add_explicit(&probe->failures, 1, LIB_MEMORY_ORDER_RELAXED);
}

static void kvm_console_test_retirement_deliver(void *opaque, const lib_base_sync_task *task)
{
    (void)task;
    kvm_console_test_delivery_context *context = (kvm_console_test_delivery_context *)opaque;
    lib_console_event event = { 0 };
    event.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    event.binding_generation = 1u;
    event.value.raw_key.virtual_key = 'A';
    event.value.raw_key.pressed = LIB_TRUE;
    lib_test_assert(lib_console_deliver_event(context->console, &event) == LIB_STATUS_OK);
    lib_base_sync_event_signal(context->done);
}

static void kvm_console_test_retirement_destroy(void *opaque, const lib_base_sync_task *task)
{
    (void)task;
    kvm_console_test_destroy_context *context = (kvm_console_test_destroy_context *)opaque;
    lib_test_assert(kvm_console_destroy(context->console) == LIB_STATUS_OK);
    lib_base_sync_event_signal(context->done);
}

static void kvm_console_test_check_retirement(lib_i32 fault)
{
    kvm_console_test_retirement_probe probe = { 0 };
    kvm_console_options options = {0};
    kvm_base_component_delivery callbacks = { 0 };
    kvm_console *console = LIB_NULL;
    kvm_console_test_delivery_context delivery = { 0 };
    kvm_console_test_destroy_context destroy = { 0 };
    lib_base_sync_task *delivery_thread;
    lib_base_sync_task *destroy_thread;
    lib_console_event late_event = { 0 };

    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.input_entered) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.release_input) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.input_done) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.retired) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.destroyed) == LIB_STATUS_OK);
    lib_test_assert(probe.input_entered && probe.release_input && probe.input_done &&
        probe.retired && probe.destroyed);
    callbacks.input_sink = kvm_console_test_retirement_input;
    callbacks.input_context = &probe;
    callbacks.failure_sink = kvm_console_test_retirement_failure;
    callbacks.failure_context = &probe;
    lib_test_assert(kvm_console_create(&options, &callbacks, &console) == LIB_STATUS_OK);
    delivery.console = lib_console_retain(kvm_console_get_console(console));
    lib_console_set_generation(delivery.console, 1u);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &delivery.done) == LIB_STATUS_OK);
    destroy.console = console;
    destroy.done = probe.destroyed;
    lib_test_assert(delivery.done != LIB_NULL);
    lib_test_assert(lib_base_sync_task_create(kvm_console_test_retirement_deliver, &delivery, &delivery_thread) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(probe.input_entered, LIB_UINT32_MAX) == LIB_BASE_SYNC_WAIT_SIGNALED);
    if (fault) {
        lib_atomic_i32_store_explicit(&kvm_console_test_fail_wake, 1, LIB_MEMORY_ORDER_RELEASE);
        lib_base_sync_event_signal(console->base.mailboxes.wake);
    }
    lib_test_assert(lib_base_sync_task_create(kvm_console_test_retirement_destroy, &destroy, &destroy_thread) == LIB_STATUS_OK);
    /* The component cannot retire or free itself while a copied key callback
       is still active. No timer is involved in this proof. */
    lib_test_assert(lib_base_sync_event_wait(probe.destroyed, 0u) == LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_base_sync_event_signal(probe.release_input);
    lib_test_assert(lib_base_sync_event_wait(delivery.done, LIB_UINT32_MAX) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_wait(probe.retired, LIB_UINT32_MAX) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(lib_base_sync_event_wait(probe.destroyed, LIB_UINT32_MAX) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(probe.event_count == 2);
    lib_test_assert(probe.events[0].type == KVM_TYPES_EVENT_KEY);
    lib_test_assert(probe.events[1].type == KVM_TYPES_EVENT_SOURCE_RETIRED);
    lib_test_assert(probe.failures == fault);
    lib_test_assert(lib_base_sync_task_destroy(delivery_thread) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_task_destroy(destroy_thread) == LIB_STATUS_OK);
    late_event.kind = LIB_CONSOLE_EVENT_RAW_KEY;
    late_event.binding_generation = 1u;
    late_event.value.raw_key.virtual_key = 'B';
    late_event.value.raw_key.pressed = LIB_TRUE;
    lib_test_assert(lib_console_deliver_event(delivery.console, &late_event) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(probe.event_count == 2 && probe.failures == fault);
    lib_console_release(delivery.console);
    lib_base_sync_event_destroy(delivery.done);
    lib_base_sync_event_destroy(probe.input_entered);
    lib_base_sync_event_destroy(probe.release_input);
    lib_base_sync_event_destroy(probe.input_done);
    lib_base_sync_event_destroy(probe.retired);
    lib_base_sync_event_destroy(probe.destroyed);
}

static lib_base_sync_event *kvm_console_test_write_called;
static lib_status kvm_console_test_write_result;
static lib_status kvm_console_test_failing_frame(void *context,
    lib_console *source, lib_u32 generation, const lib_console_text_frame *frame)
{
    lib_test_assert(source && generation);
    (void)context; (void)frame;
    lib_base_sync_event_signal(kvm_console_test_write_called);
    return kvm_console_test_write_result;
}
static void kvm_console_test_check_io_failure(lib_i32 reader, lib_status output_status)
{
    kvm_console_test_retirement_probe probe = { 0 };
    kvm_console_options options = {0};
    kvm_base_component_delivery callbacks = { 0 };
    kvm_console *console;
    static kvm_types_text_frame frame;
    lib_atomic_i32_store_explicit(&kvm_console_test_fail_wake, 0, LIB_MEMORY_ORDER_RELEASE);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.retired) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &kvm_console_test_write_called) == LIB_STATUS_OK);
    callbacks.input_sink = kvm_console_test_retirement_input; callbacks.input_context = &probe;
    callbacks.failure_sink = kvm_console_test_retirement_failure; callbacks.failure_context = &probe;
    lib_test_assert(kvm_console_create(&options, &callbacks, &console) == LIB_STATUS_OK);
    lib_console *logical = kvm_console_get_console(console);
    lib_console_set_generation(logical, 1u);
    if (reader) {
        lib_console_event event = { 0 };
        event.kind = LIB_CONSOLE_EVENT_IO_FAILURE; event.binding_generation = 1u;
        lib_test_assert(lib_console_deliver_event(logical, &event) == LIB_STATUS_OK);
    } else {
        kvm_console_test_write_result = output_status;
        const lib_console_output_binding output = { LIB_NULL, kvm_console_test_failing_frame, LIB_NULL, 1u };
        lib_console_set_output_binding(logical, &output);
        lib_test_assert(kvm_base_console_frame_prepare(&frame, 80u, 25u, 80u, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(kvm_fixtures_test_console_frame(console, kvm_console_test_frames, &frame) == LIB_STATUS_OK);
        lib_test_assert(lib_base_sync_event_wait(kvm_console_test_write_called, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    }
    if (reader || output_status == LIB_STATUS_IO_ERROR)
        lib_test_assert(lib_base_sync_event_wait(probe.retired, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(kvm_console_destroy(console) == LIB_STATUS_OK);
    lib_test_assert(probe.event_count == 1 && probe.events[0].type == KVM_TYPES_EVENT_SOURCE_RETIRED);
    lib_test_assert(probe.failures == (reader || output_status == LIB_STATUS_IO_ERROR));
    lib_base_sync_event_destroy(probe.retired); lib_base_sync_event_destroy(kvm_console_test_write_called);
    kvm_base_console_frame_release(&frame);
}

static lib_u32 kvm_console_test_frame_writes;
static const lib_console_event kvm_console_test_redraw = { .kind=LIB_CONSOLE_EVENT_REDRAW, .binding_generation=1 };
static char kvm_console_test_last_frame_text;
static lib_i32 kvm_console_test_stop_after_publication;
static kvm_console *kvm_console_test_publishing_console;
static kvm_types_text_frame kvm_console_test_next_frame;
static lib_status kvm_console_test_activation_frame(void *opaque,
    lib_console *source, lib_u32 generation, const lib_console_text_frame *frame)
{
    lib_test_assert(source && generation);
    (void)opaque;
    ++kvm_console_test_frame_writes;
    kvm_console_test_last_frame_text=(char)frame->cells[0].character;
    if (frame->cells[0].character=='A') {
        kvm_console_test_next_frame.cells[0] = kvm_base_text_glyph('B', 0u);
        lib_test_assert(kvm_fixtures_test_console_frame(kvm_console_test_publishing_console, kvm_console_test_frames,&kvm_console_test_next_frame)==0);
        /* A redraw while A is processing must never replace the pending B. */
        lib_test_assert(lib_console_deliver_event(source,&kvm_console_test_redraw)==0);
        if (kvm_console_test_stop_after_publication) {
            lib_console_event activation={0};
            activation.kind=LIB_CONSOLE_EVENT_ACTIVATED;
            activation.binding_generation=1;
            lib_test_assert(kvm_base_component_request_stop(&kvm_console_test_publishing_console->base)==0);
            lib_test_assert(lib_console_deliver_event(kvm_console_get_console(kvm_console_test_publishing_console),
                &activation)==0);
            lib_test_assert(lib_console_deliver_event(source,&kvm_console_test_redraw)==0);
        }
    }
    return kvm_console_test_write_result;
}
static void kvm_console_test_idle_frame(void)
{
    while (!lib_atomic_i32_load_explicit(&kvm_console_test_idle_count, LIB_MEMORY_ORDER_ACQUIRE))
        lib_test_assert(lib_base_sync_event_wait(kvm_console_test_frame_idle, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_atomic_i32_fetch_add_explicit(&kvm_console_test_idle_count, -1, LIB_MEMORY_ORDER_RELAXED);
}
static void kvm_console_test_check_activation_frame(void)
{
    kvm_console_test_retirement_probe probe={0};
    kvm_console_options options = {0};
    kvm_base_component_delivery callbacks = {0};
    lib_console_event activated={0};
    kvm_console *c;
    lib_atomic_i32_store_explicit(&kvm_console_test_fail_wake, 0, LIB_MEMORY_ORDER_RELEASE);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &kvm_console_test_frame_idle) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.retired) == LIB_STATUS_OK);
    callbacks.input_sink=kvm_console_test_retirement_input; callbacks.input_context=&probe;
    callbacks.failure_sink=kvm_console_test_retirement_failure; callbacks.failure_context=&probe;
    lib_test_assert(kvm_console_create(&options, &callbacks, &c)==0); kvm_console_test_idle_frame();
    lib_console *logical=kvm_console_get_console(c);
    lib_console_set_generation(logical,1);
    const lib_console_output_binding output = { LIB_NULL, kvm_console_test_activation_frame, LIB_NULL, 1u };
    lib_console_set_output_binding(logical, &output);
    activated.kind=LIB_CONSOLE_EVENT_ACTIVATED; activated.binding_generation=1;
    lib_test_assert(lib_console_deliver_event(logical,&activated)==0); kvm_console_test_idle_frame();
    lib_test_assert(lib_console_deliver_event(logical,&kvm_console_test_redraw)==0); kvm_console_test_idle_frame();
    lib_test_assert(kvm_console_test_frame_writes==0); /* Neither event invents an empty frame. */
    lib_test_assert(kvm_base_console_frame_prepare(&kvm_console_test_next_frame, 80u, 25u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    for (lib_u32 i=0;i<256;++i) {
        kvm_console_test_next_frame.font->characters.primary[i]=(lib_u16)i;
        kvm_console_test_next_frame.font->characters.secondary[i]=(lib_u16)i;
    }
    kvm_console_test_next_frame.cells[0] = kvm_base_text_glyph('X', 0u); kvm_console_test_write_result=LIB_STATUS_OK;
    lib_test_assert(kvm_fixtures_test_console_frame(c, kvm_console_test_frames,&kvm_console_test_next_frame)==0); kvm_console_test_idle_frame();
    lib_test_assert(kvm_console_test_frame_writes==1 && kvm_base_component_mailboxes_take_frame(&c->base.mailboxes, LIB_NULL) == LIB_NULL);
    {
        kvm_types_text_frame *rejected = kvm_base_frame_exchange_writer(kvm_console_test_frames);
        kvm_base_console_frame_release(rejected);
        lib_test_assert(kvm_fixtures_test_console_frame(LIB_NULL, kvm_console_test_frames,&kvm_console_test_next_frame)==LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(kvm_fixtures_test_console_frame(c, kvm_console_test_frames,LIB_NULL)==LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(kvm_base_console_frame_commit(kvm_console_test_frames) == LIB_STATUS_INVALID_ARGUMENT);
        lib_test_assert(kvm_base_console_frame_prepare(rejected, 80u, 25u, 80u, LIB_TRUE) == LIB_STATUS_OK);
        rejected->text_columns=81; rejected->text_rows=25;
        lib_test_assert(kvm_base_console_frame_commit(kvm_console_test_frames) == LIB_STATUS_INVALID_ARGUMENT);
        rejected->text_columns=80; rejected->text_rows=51;
        lib_test_assert(kvm_base_console_frame_commit(kvm_console_test_frames) == LIB_STATUS_INVALID_ARGUMENT);
        rejected->text_rows=25; rejected->font->characters.secondary[255]=0xd800;
        lib_test_assert(kvm_base_console_frame_commit(kvm_console_test_frames) == LIB_STATUS_INVALID_ARGUMENT);
        rejected->font->characters.secondary[255]=0;
        rejected->font->characters.primary[255]=0xdfff;
        lib_test_assert(kvm_base_console_frame_commit(kvm_console_test_frames) == LIB_STATUS_INVALID_ARGUMENT);
        rejected->font->characters.primary[255]=0;
        /* Both color nibbles and underline now have exact widths. Reject
         * malformed symbols and cell boundaries before waking the worker. */
        const kvm_types_text_cell invalid[] = {
            0xd800u, KVM_TYPES_TEXT_GLYPH_BASE + 512u, LIB_UINT32_MAX,
            kvm_base_text_character('A', 0u, KVM_TYPES_TEXT_WIDE),
            kvm_base_text_character(0u, 0u, KVM_TYPES_TEXT_TAIL)
        };
        for (lib_size index = 0; index < sizeof(invalid) / sizeof(invalid[0]); ++index) {
            rejected->cells[1999] = invalid[index];
            lib_test_assert(kvm_base_console_frame_commit(kvm_console_test_frames) == LIB_STATUS_INVALID_ARGUMENT);
        }
        lib_test_assert(kvm_base_component_mailboxes_take_frame(&c->base.mailboxes, LIB_NULL) == LIB_NULL);
        lib_test_assert(kvm_console_test_frame_writes==1 && probe.failures==0);
        lib_test_assert(lib_atomic_i32_load_explicit(&kvm_console_test_idle_count, LIB_MEMORY_ORDER_ACQUIRE) == 0);
        /* The worker is parked after its previous write; no rejected request
         * may signal the existing auto-reset wake event. */
        lib_test_assert(lib_base_sync_event_wait(c->base.mailboxes.wake,0)==LIB_BASE_SYNC_WAIT_TIMED_OUT);
        kvm_base_console_frame_release(rejected);
    }
    kvm_console_test_write_result=LIB_STATUS_OK;
    lib_test_assert(lib_console_deliver_event(logical,&activated)==0); kvm_console_test_idle_frame();
    lib_test_assert(kvm_console_test_frame_writes==2 && kvm_console_test_last_frame_text=='X' && kvm_base_component_mailboxes_take_frame(&c->base.mailboxes, LIB_NULL) == LIB_NULL);
    lib_test_assert(lib_console_deliver_event(logical,&activated)==0); kvm_console_test_idle_frame();
    lib_test_assert(kvm_console_test_frame_writes==3 && kvm_console_test_last_frame_text=='X');
    lib_console_set_generation(logical,2);
    lib_test_assert(lib_console_deliver_event(logical,&kvm_console_test_redraw)==0);
    lib_test_assert(lib_base_sync_event_wait(c->base.mailboxes.wake,0)==LIB_BASE_SYNC_WAIT_TIMED_OUT);
    lib_console_set_generation(logical,1);
    lib_test_assert(lib_console_deliver_event(logical,&kvm_console_test_redraw)==0); kvm_console_test_idle_frame();
    lib_test_assert(kvm_console_test_frame_writes==4 && kvm_console_test_last_frame_text=='X');
    kvm_console_test_publishing_console=c; kvm_console_test_next_frame.cells[0] = kvm_base_text_glyph('A', 0u);
    lib_test_assert(kvm_fixtures_test_console_frame(c, kvm_console_test_frames,&kvm_console_test_next_frame)==0);
    kvm_console_test_idle_frame(); kvm_console_test_idle_frame();
    lib_test_assert(kvm_console_test_frame_writes==6 && kvm_console_test_last_frame_text=='B' && kvm_base_component_mailboxes_take_frame(&c->base.mailboxes, LIB_NULL) == LIB_NULL);
    kvm_console_test_next_frame.cells[0] = kvm_base_text_glyph('A', 0u); kvm_console_test_stop_after_publication=1;
    lib_test_assert(kvm_fixtures_test_console_frame(c, kvm_console_test_frames,&kvm_console_test_next_frame)==0);
    lib_test_assert(lib_base_sync_event_wait(probe.retired,5000)==LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(kvm_fixtures_test_console_frame(c, kvm_console_test_frames,&kvm_console_test_next_frame)==LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_console_destroy(c) == LIB_STATUS_OK);
    lib_test_assert(probe.event_count==1 && probe.failures==0 && kvm_console_test_frame_writes==7);
    lib_base_sync_event_destroy(probe.retired); lib_base_sync_event_destroy(kvm_console_test_frame_idle); kvm_console_test_frame_idle=LIB_NULL;
    kvm_base_console_frame_release(&kvm_console_test_next_frame);
}

static kvm_types_input_event kvm_console_test_reset_events[16];
static lib_u32 kvm_console_test_reset_event_count;
static lib_bool kvm_console_test_reset_input(void *opaque, const kvm_types_input_event *event)
{
    (void)opaque;
    lib_test_assert(kvm_console_test_reset_event_count < 16);
    kvm_console_test_reset_events[kvm_console_test_reset_event_count++] = *event;
    return LIB_TRUE;
}
static void kvm_console_test_reset_failure(void *opaque, lib_u64 id, lib_status status)
{ (void)opaque; (void)id; (void)status; lib_test_assert(0); }
static lib_base_sync_event *kvm_console_test_acked;
static lib_bool kvm_console_test_ack_input(void *opaque, const kvm_types_input_event *event)
{
    lib_test_assert(event->origin.source == KVM_TYPES_INPUT_CONSOLE && event->origin.identity != 0u);
    kvm_console_test_reset_input(opaque, event);
    if (event->type == KVM_TYPES_EVENT_ACK)
        lib_test_assert(lib_base_sync_event_signal(kvm_console_test_acked) == LIB_STATUS_OK);
    return LIB_TRUE;
}

static void kvm_console_test_check_ack(void)
{
    kvm_console *console;
    kvm_console_options options = {0};
    kvm_base_component_delivery callbacks = { .input_sink = kvm_console_test_ack_input, .failure_sink = kvm_console_test_reset_failure };
    kvm_base_frame_exchange *exchange;
    kvm_types_text_frame frame = { 0 };
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(frame), kvm_base_console_frame_retire,
        &exchange) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_create(&options, &callbacks, &console) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_console_frame_prepare(&frame, 80u, 25u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_AUTO_RESET, &kvm_console_test_acked) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_acked && kvm_console_request_ack(console) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(kvm_console_test_acked, 5000) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(kvm_console_test_reset_events[0].data.ack.status == LIB_STATUS_OK);
    lib_test_assert(kvm_fixtures_test_console_frame(console, exchange, &frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_request_ack(console) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_request_ack(console) == LIB_STATUS_OK);
    /* Even an immediate destroy must drain both accepted ACK requests. */
    lib_test_assert(kvm_console_destroy(console) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_reset_event_count == 4 && kvm_console_test_reset_events[3].type == KVM_TYPES_EVENT_SOURCE_RETIRED);
    for (lib_u32 i = 0; i < 3; ++i) {
        lib_test_assert(kvm_console_test_reset_events[i].type == KVM_TYPES_EVENT_ACK);
        lib_test_assert(kvm_console_test_reset_events[i].origin.identity == kvm_console_test_reset_events[3].origin.identity);
        if (i) lib_test_assert(kvm_console_test_reset_events[i].data.ack.status == LIB_STATUS_INVALID_STATE);
    }
    lib_base_sync_event_destroy(kvm_console_test_acked);
    kvm_console_test_reset_event_count = 0;
    kvm_base_console_frame_release(&frame);
    kvm_base_frame_exchange_destroy(exchange);
}

static void kvm_console_test_deliver_and_count(lib_console *console, const lib_console_event *event, lib_u32 count)
{
    lib_test_assert(lib_console_deliver_event(console, event) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_reset_event_count == count);
}

static void kvm_console_test_check_mouse(lib_console *logical, lib_console_event *event, lib_u32 count,
    lib_i32 dx, lib_i32 dy)
{
    event->kind = LIB_CONSOLE_EVENT_RAW_MOUSE;
    kvm_console_test_deliver_and_count(logical, event, count);
    const kvm_types_input_event *input = &kvm_console_test_reset_events[count - 1u];
    const lib_console_raw_mouse *raw = &event->value.raw_mouse;
    lib_test_assert(input->type == KVM_TYPES_EVENT_MOUSE && input->data.mouse.relative && input->data.mouse.cell_valid);
    lib_test_assert(input->data.mouse.absolute_x == raw->column && input->data.mouse.absolute_y == raw->row);
    lib_test_assert(input->data.mouse.delta_x == dx && input->data.mouse.delta_y == dy);
    lib_test_assert(input->data.mouse.wheel_x == raw->wheel_x && input->data.mouse.wheel_y == raw->wheel_y);
    lib_test_assert(input->data.mouse.buttons == raw->buttons && input->data.mouse.double_click == raw->double_click);
}

static void kvm_console_test_check_input_reset(void)
{
    kvm_console *c;
    kvm_console_options options = {0};
    kvm_base_component_delivery callbacks = { .input_sink=kvm_console_test_reset_input, .failure_sink=kvm_console_test_reset_failure };
    lib_console_event e = { .kind=LIB_CONSOLE_EVENT_RAW_KEY, .binding_generation=1 };
    static kvm_types_text_frame frame;
    lib_test_assert(kvm_base_console_frame_prepare(&frame, 80u, 25u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_hotkey_registry_register(&options.hotkeys,
        &(kvm_base_hotkey_registration){ 'P', 3, "CAP", LIB_FALSE }) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_create(&options, &callbacks, &c)==0);
    lib_console *logical=kvm_console_get_console(c);
    lib_console_set_generation(logical,1);
    e.value.raw_key=(lib_key_record){ .virtual_key=0x11, .scan_code=0x1d,
        .pressed=LIB_TRUE, .control_state=LIB_KEY_STATE_LEFT_CONTROL };
    kvm_console_test_deliver_and_count(logical, &e, 0u);
    /* A stale reset must leave the pending surrogate intact. */
    e.value.raw_key=(lib_key_record){ .pressed=LIB_TRUE, .utf16=0xd83d };
    kvm_console_test_deliver_and_count(logical, &e, 2u);
    lib_test_assert(kvm_console_test_reset_events[0].type==KVM_TYPES_EVENT_KEY && kvm_console_test_reset_events[0].data.key.key==LIB_KEY_CONTROL);
    lib_test_assert(kvm_console_test_reset_events[1].type==KVM_TYPES_EVENT_KEY && kvm_console_test_reset_events[1].data.key.utf16==0xd83d &&
        !kvm_console_test_reset_events[1].data.key.scalar);
    e.value.raw_mouse=(lib_console_raw_mouse){ .buttons=LIB_MOUSE_BUTTON_MIDDLE, .double_click=LIB_TRUE };
    kvm_console_test_check_mouse(logical, &e, 3u, 0, 0);
    lib_test_assert(kvm_fixtures_test_console_frame(c, kvm_console_test_frames,&frame)==0); /* No output sink: pending. */
    lib_console_set_generation(logical,2);
    e.kind=LIB_CONSOLE_EVENT_INPUT_RESET;
    kvm_console_test_deliver_and_count(logical, &e, 3u);
    lib_test_assert(c->base.hotkey_matcher.held_count==1 && c->keyboard.pending_high_surrogate==0xd83d);
    e.binding_generation=2;
    kvm_console_test_deliver_and_count(logical, &e, 5u);
    lib_test_assert(kvm_console_test_reset_events[3].type==KVM_TYPES_EVENT_MOUSE &&
        !kvm_console_test_reset_events[3].data.mouse.double_click && kvm_console_test_reset_events[3].data.mouse.buttons==0u && !kvm_console_test_reset_events[3].data.mouse.cell_valid &&
        kvm_console_test_reset_events[4].type==KVM_TYPES_EVENT_INPUT_RESET &&
        !c->keyboard.pending_high_surrogate && !c->keyboard.pending_repeat_count &&
        !c->base.hotkey_matcher.held_count && c->base.hotkey_matcher.registry.count==1);
    {
        lib_u32 columns = 0u;
        lib_test_assert(kvm_base_frame_exchange_observe_latest(kvm_console_test_frames,
            kvm_console_test_observe_text_columns, &columns) && columns == 80u);
    }
    e.kind=LIB_CONSOLE_EVENT_RAW_KEY;
    e.value.raw_key=(lib_key_record){ .pressed=LIB_TRUE, .utf16=0xde00 };
    kvm_console_test_deliver_and_count(logical, &e, 6u);
    lib_test_assert(kvm_console_test_reset_events[5].type==KVM_TYPES_EVENT_KEY && kvm_console_test_reset_events[5].data.key.utf16==0xde00 &&
        !kvm_console_test_reset_events[5].data.key.scalar);
    e.value.raw_key=(lib_key_record){ .virtual_key='A', .scan_code=0x1e, .pressed=LIB_TRUE };
    kvm_console_test_deliver_and_count(logical, &e, 7u);
    lib_test_assert(kvm_console_test_reset_events[6].type==KVM_TYPES_EVENT_KEY && kvm_console_test_reset_events[6].data.key.key=='A');
    e.value.raw_mouse=(lib_console_raw_mouse){ .column=61, .row=21 };
    kvm_console_test_check_mouse(logical, &e, 8u, 0, 0);
    ++e.value.raw_mouse.column; ++e.value.raw_mouse.row;
    e.value.raw_mouse.buttons=LIB_MOUSE_BUTTON_LEFT|LIB_MOUSE_BUTTON_RIGHT;
    e.value.raw_mouse.wheel_x=-30;
    e.value.raw_mouse.wheel_y=60;
    kvm_console_test_check_mouse(logical, &e, 9u, 8, 16);
    lib_test_assert(kvm_console_test_reset_events[8].origin.identity == kvm_console_test_reset_events[7].origin.identity);
    e.kind=LIB_CONSOLE_EVENT_RAW_KEY;
    e.value.raw_key=(lib_key_record){ .virtual_key='P', .scan_code=0x19,
        .pressed=LIB_TRUE, .control_state=LIB_KEY_STATE_LEFT_CONTROL|LIB_KEY_STATE_LEFT_ALT };
    kvm_console_test_deliver_and_count(logical, &e, 10u);
    lib_test_assert(kvm_console_test_reset_events[9].type==KVM_TYPES_EVENT_HOTKEY); /* Accepted snapshot policy survives. */
    lib_test_assert(kvm_console_destroy(c) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_test_reset_event_count==11 && kvm_console_test_reset_events[10].type==KVM_TYPES_EVENT_SOURCE_RETIRED);
    kvm_base_console_frame_release(&frame);
}

static void kvm_console_test_invalid_control_failure(void *opaque, lib_u64 identity, lib_status status)
{
    kvm_console_test_retirement_probe *probe = opaque;
    lib_test_assert(identity && status == LIB_STATUS_INVALID_ARGUMENT);
    lib_atomic_i32_fetch_add_explicit(&probe->failures, 1, LIB_MEMORY_ORDER_RELAXED);
}

static void kvm_console_test_check_invalid_control(void)
{
    kvm_console_test_retirement_probe probe = { 0 };
    kvm_console_options options = {0};
    kvm_base_component_delivery callbacks = { .input_sink=kvm_console_test_retirement_input,
        .input_context=&probe, .failure_sink=kvm_console_test_invalid_control_failure,
        .failure_context=&probe };
    kvm_base_component_control control = { .kind=LIB_UINT32_MAX };
    kvm_console *console;
    lib_test_assert(lib_base_sync_event_create(LIB_BASE_SYNC_EVENT_MANUAL_RESET, &probe.retired) == LIB_STATUS_OK);
    lib_test_assert(probe.retired && kvm_console_create(&options, &callbacks, &console) == LIB_STATUS_OK);
    lib_test_assert(kvm_base_component_enqueue_control(&console->base, &control) == LIB_STATUS_OK);
    lib_test_assert(lib_base_sync_event_wait(probe.retired, 5000u) == LIB_BASE_SYNC_WAIT_SIGNALED);
    lib_test_assert(kvm_base_component_enqueue_control(&console->base, &control) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(kvm_console_destroy(console) == LIB_STATUS_OK);
    lib_test_assert(probe.failures == 1 && probe.event_count == 1);
    lib_base_sync_event_destroy(probe.retired);
}

static lib_status kvm_console_test_capture_characters(void *opaque,
    lib_console *source, lib_u32 generation, const lib_console_text_frame *frame)
{
    lib_test_assert(source && generation);
    lib_console_text_frame *captured = opaque;
    lib_console_cell *cells = captured->cells;
    *captured = *frame;
    captured->cells = cells;
    lib_memory_copy(cells, frame->cells, frame->capacity * sizeof(*cells));
    return LIB_STATUS_OK;
}

static void kvm_console_test_check_frame_change(kvm_console *console, kvm_types_text_frame *frame,
    kvm_types_text_frame *previous, lib_console_text_frame *captured)
{
    lib_test_assert(kvm_console_publish_text_frame(console, frame, previous) == LIB_STATUS_OK);
    lib_test_assert(!captured->cells_unchanged);
    lib_test_assert(kvm_fixtures_test_console_frame_copy(previous, frame) == LIB_STATUS_OK);
}

static void kvm_console_test_check_direct_text(kvm_console *console, lib_console_text_frame *captured)
{
    kvm_types_text_cell cells[] = {
        kvm_base_text_character(0x4e2du, 0x117u, KVM_TYPES_TEXT_WIDE), kvm_base_text_character(0, 0, KVM_TYPES_TEXT_TAIL),
        kvm_base_text_character(0x1f600u, 0x42u, KVM_TYPES_TEXT_WIDE), kvm_base_text_character(0, 0, KVM_TYPES_TEXT_TAIL),
        0xd800u, kvm_base_text_character(0x1f600u, 1u, KVM_TYPES_TEXT_NARROW), 'B', 0x3042u, 0xac00u, 0xdc00u
    };
    kvm_types_text_frame text = { .cells = cells, .capacity = 10, .text_columns = 4, .text_rows = 2, .stride = 5 };
    lib_test_assert(kvm_base_text_frame_validate(&text) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_publish_text_frame(console, &text, LIB_NULL) == LIB_STATUS_OK);
    const lib_u16 expected[] = { 0x4e2du, ' ', 0xd83du, 0xde00u, 0xfffdu, 'B', 0x3042u, 0xac00u };
    for (lib_size i = 0; i < sizeof(expected)/sizeof(expected[0]); ++i)
        lib_test_assert(captured->cells[i].character == expected[i]);
    lib_test_assert(captured->cells[1].attribute == 0x17 && captured->cells[1].underline);
    lib_test_assert(captured->cells[3].attribute == 0x42 && !captured->cells[3].underline);
    lib_test_assert(kvm_console_publish_text_frame(console, &text, &text) == LIB_STATUS_OK);
    lib_test_assert(captured->cells_unchanged);
    cells[2] = kvm_base_text_character(0x1f601u, 0x42u, KVM_TYPES_TEXT_WIDE);
    lib_test_assert(kvm_console_publish_text_frame(console, &text, &text) == LIB_STATUS_OK);
    lib_test_assert(!captured->cells_unchanged && captured->cells[3].character == 0xde01u);
}

static void kvm_console_test_check_cursor_projection(kvm_console *console, kvm_types_text_frame *frame,
    const lib_console_text_frame *captured)
{
    /* KVM scanlines are normalized before the independent Console boundary. */
    const struct {
        lib_u32 height;
        kvm_types_text_cursor_span span;
        lib_bool visible;
        lib_u32 out_top, out_bottom;
    } cases[] = {
        {0, {14, 2}, LIB_TRUE, 14, 15}, {16, {20, 2}, LIB_FALSE, 0, 0},
        {16, {14, 18}, LIB_TRUE, 14, 15}, {16, {4, 4}, LIB_TRUE, 4, 7},
        {8, {7, 249}, LIB_TRUE, 7, 7}, {16, {0, LIB_UINT32_MAX}, LIB_TRUE, 1, 0},
        {512, {0, LIB_UINT32_MAX}, LIB_TRUE, 1, 0}, {16, {0, 16}, LIB_TRUE, 1, 0},
        {16, {0, 0}, LIB_FALSE, 0, 0}
    };
    for (lib_u32 i = 0; i < sizeof(cases)/sizeof(cases[0]); ++i) {
        frame->font_height = cases[i].height;
        frame->cursor[0] = cases[i].span;
        frame->cursor_mode = KVM_TYPES_CURSOR_SOURCE;
        frame->cursor_phase = LIB_FALSE;
        lib_test_assert(kvm_console_publish_text_frame(console, frame, LIB_NULL) == LIB_STATUS_OK);
        lib_test_assert(captured->font_height == (cases[i].height ? cases[i].height : KVM_TYPES_TEXT_FONT_DEFAULT_HEIGHT));
        lib_test_assert(captured->cursor_visible == cases[i].visible);
        lib_test_assert(captured->cursor_top == cases[i].out_top && captured->cursor_bottom == cases[i].out_bottom);
    }
    frame->cursor[0] = (kvm_types_text_cursor_span){0u, 2u};
    frame->cursor[1] = (kvm_types_text_cursor_span){12u, 4u};
    const lib_i32 outside[][2] = { {-1,0}, {0,-1}, {(lib_i32)frame->text_columns,0}, {0,(lib_i32)frame->text_rows} };
    for (lib_size i = 0; i < sizeof(outside)/sizeof(outside[0]); ++i) {
        frame->cursor_column = outside[i][0];
        frame->cursor_row = outside[i][1];
        lib_test_assert(kvm_console_publish_text_frame(console, frame, LIB_NULL) == LIB_STATUS_OK);
        lib_test_assert(!captured->cursor_visible);
    }
    frame->cursor_column = frame->cursor_row = 0;
    for (lib_u32 mode = KVM_TYPES_CURSOR_DISABLED; mode <= KVM_TYPES_CURSOR_SOURCE; ++mode) {
        frame->cursor_mode = (kvm_types_cursor_mode)mode;
        for (lib_u32 phase = 0; phase < 2; ++phase) {
            frame->cursor_phase = (lib_bool)phase;
            lib_test_assert(kvm_console_publish_text_frame(console, frame, LIB_NULL) == LIB_STATUS_OK);
            lib_test_assert(captured->cursor_visible == (mode != KVM_TYPES_CURSOR_DISABLED));
            if (mode != KVM_TYPES_CURSOR_DISABLED)
                lib_test_assert(captured->cursor_top == 0u && captured->cursor_bottom == 1u);
        }
    }
}

static void kvm_console_test_check_character_banks(void)
{
    kvm_console console = { 0 };
    kvm_types_text_frame frame = {0}, previous = {0}, decorated = {0}, same = {0};
    lib_console_cell cells[4000];
    lib_console_text_frame captured = {.cells = cells};
    lib_test_assert(kvm_base_console_frame_prepare(&frame, 80u, 50u, 80u, LIB_TRUE) == LIB_STATUS_OK);
    frame.text_columns=2u; frame.text_rows=1u;
    lib_console_output_binding binding = { LIB_NULL, kvm_console_test_capture_characters, &captured, 1u };
    lib_test_assert(lib_console_create(&console.logical_console) == LIB_STATUS_OK);
    lib_console_set_output_binding(console.logical_console, &binding);
    kvm_console_test_check_direct_text(&console, &captured);
    frame.cells[0] = kvm_base_text_glyph(65u, 0u);
    frame.cells[1] = kvm_base_text_glyph(65u, 8u);
    frame.font->characters.primary[65] = 0x263a;
    frame.font->characters.secondary[65] = 0x2665;
    lib_test_assert(kvm_console_publish_text_frame(&console, &frame, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(captured.cells[0].character == 0x263a && captured.cells[1].character == 0x263a);
    frame.cells[1] = kvm_base_text_glyph(256u + 65u, 8u);
    lib_test_assert(kvm_console_publish_text_frame(&console, &frame, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(captured.cells[0].character == 0x263a && captured.cells[1].character == 0x2665);
    frame.font->characters.secondary[65] = 0x03a9;
    lib_test_assert(kvm_console_publish_text_frame(&console, &frame, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(captured.cells[1].character == 0x03a9);
    for (lib_u32 bank = 0; bank < 2; ++bank) {
        for (lib_u32 attribute=0;attribute<256;++attribute) {
            frame.cells[1] = kvm_base_text_glyph(65u + 256u * bank, attribute);
            lib_test_assert(kvm_console_publish_text_frame(&console,&frame, LIB_NULL)==LIB_STATUS_OK);
            lib_test_assert(captured.cells[1].character==(bank ? 0x03a9 : 0x263a));
            lib_test_assert(captured.cells[1].attribute == attribute);
        }
    }
    frame.cells[1] = kvm_base_text_glyph(256u + 65u, 0xf1u);
    lib_test_assert(kvm_console_publish_text_frame(&console,&frame, LIB_NULL)==LIB_STATUS_OK);
    lib_test_assert(captured.cells[1].character==0x03a9 && (captured.cells[1].attribute & 15u)==1);
    frame.text_rows = 2;
    frame.cells[80u] = kvm_base_text_glyph(66u, 0x43u);
    frame.cells[80u + 1u] = kvm_base_text_glyph(256u + 67u, 0x65u);
    frame.font->characters.primary[66] = 0x2500;
    frame.font->characters.secondary[67] = 0x2588;
    lib_test_assert(kvm_console_publish_text_frame(&console, &frame, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(captured.stride == 2u && captured.capacity == 4u);
    lib_test_assert(captured.cells[2].character == 0x2500 && captured.cells[2].attribute == 0x43u);
    lib_test_assert(captured.cells[3].character == 0x2588 && captured.cells[3].attribute == 0x65u);
    frame.text_columns = 80;
    frame.text_rows = 50;
    frame.cells[3999] = kvm_base_text_glyph(256u + 67u, 0x65u);
    lib_test_assert(kvm_console_publish_text_frame(&console, &frame, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(captured.rows == 50 && captured.cells[3999].character == 0x2588 &&
        captured.cells[3999].attribute == 0x65u);
    lib_test_assert(!captured.cells_unchanged);
    lib_test_assert(kvm_fixtures_test_console_frame_copy(&previous, &frame) == LIB_STATUS_OK);
    lib_test_assert(kvm_console_publish_text_frame(&console, &frame, &previous) == LIB_STATUS_OK);
    lib_test_assert(captured.cells_unchanged);
    lib_test_assert(kvm_fixtures_test_console_frame_copy(&frame, &previous) == LIB_STATUS_OK);
    frame.cells[3999] = kvm_base_text_glyph(256u + 67u, 0x64u);
    kvm_console_test_check_frame_change(&console, &frame, &previous, &captured);
    frame.cells[3999] = kvm_base_text_glyph(256u + 67u, 0x74u);
    kvm_console_test_check_frame_change(&console, &frame, &previous, &captured);
    frame.font->characters.secondary[67] = 'X';
    kvm_console_test_check_frame_change(&console, &frame, &previous, &captured);
    frame.cells[3999] = kvm_base_text_glyph(67u, 0x74u);
    kvm_console_test_check_frame_change(&console, &frame, &previous, &captured);
    frame.cells[3999] = kvm_base_text_glyph(67u, 0x174u);
    kvm_console_test_check_frame_change(&console, &frame, &previous, &captured);
    frame.text_rows = 25u;
    kvm_console_test_check_frame_change(&console, &frame, &previous, &captured);
    frame.text_columns = 40u;
    kvm_console_test_check_frame_change(&console, &frame, &previous, &captured);
    frame.cells[0] = kvm_base_text_glyph(65u, 0x100u);
    frame.underline_row = 1u;
    lib_test_assert(kvm_console_publish_text_frame(&console, &frame, &previous) == LIB_STATUS_OK);
    lib_test_assert(!captured.cells_unchanged && captured.cells[0].underline);
    lib_test_assert(kvm_fixtures_test_console_frame_copy(&decorated, &frame) == LIB_STATUS_OK);
    frame.underline_row = 2u;
    lib_test_assert(kvm_console_publish_text_frame(&console, &frame, &decorated) == LIB_STATUS_OK);
    lib_test_assert(captured.cells_unchanged && captured.cells[0].underline);
    frame.underline_row = 16u;
    lib_test_assert(kvm_console_publish_text_frame(&console, &frame, &decorated) == LIB_STATUS_OK);
    lib_test_assert(!captured.cells_unchanged && !captured.cells[0].underline);
    lib_test_assert(kvm_fixtures_test_console_frame_copy(&previous, &frame) == LIB_STATUS_OK);
    frame.cursor_column = 3;
    frame.text_palette[2] ^= 0x123456u;
    lib_test_assert(kvm_console_publish_text_frame(&console, &frame, &previous) == LIB_STATUS_OK);
    lib_test_assert(captured.cells_unchanged && captured.cursor_column == 3 &&
        captured.palette[2] == frame.text_palette[2]);
    /* Active extents retain fixed stride. Inactive cells are not converted
     * and cannot make an otherwise identical frame different. */
    const lib_u16 extents[][2] = { {1, 1}, {2, 2}, {80, 25}, {80, 50} };
    frame.text_columns = 80u;
    frame.text_rows = 50u;
    frame.font->characters.secondary[67] = 0x2588;
    for (lib_size cell = 0; cell < frame.capacity; ++cell)
        frame.cells[cell] = kvm_base_text_glyph(256u + 67u, 0x65u);
    lib_test_assert(kvm_fixtures_test_console_frame_copy(&same, &frame) == LIB_STATUS_OK);
    for (lib_size extent = 0; extent < sizeof(extents) / sizeof(extents[0]); ++extent) {
        same.text_columns = frame.text_columns = extents[extent][0];
        same.text_rows = frame.text_rows = extents[extent][1];
        for (lib_size cell = 0; cell < same.capacity; ++cell)
            same.cells[cell] = kvm_base_text_glyph(66u, 0x21u);
        for (lib_size row = 0; row < frame.text_rows; ++row) {
            lib_size start = row * frame.stride;
            lib_memory_copy(same.cells + start, frame.cells + start,
                frame.text_columns * sizeof(kvm_types_text_cell));
        }
        lib_test_assert(kvm_console_publish_text_frame(&console, &same, LIB_NULL) == LIB_STATUS_OK);
        lib_test_assert(!captured.cells_unchanged);
        lib_test_assert(kvm_console_publish_text_frame(&console, &frame, &same) == LIB_STATUS_OK);
        lib_test_assert(captured.cells_unchanged);
        lib_test_assert(captured.capacity == (lib_size)frame.text_rows * frame.text_columns);
        lib_test_assert(captured.stride == frame.text_columns);
        for (lib_size cell = 0; cell < captured.capacity; ++cell) {
            lib_test_assert(captured.cells[cell].character == 0x2588);
            lib_test_assert(captured.cells[cell].attribute == 0x65u);
        }
    }
    lib_test_assert(kvm_fixtures_test_console_frame_copy(&frame, &previous) == LIB_STATUS_OK);
    kvm_console_test_check_cursor_projection(&console, &frame, &captured);
    lib_console_release(console.logical_console);
    lib_release(console.mapped_cells);
    kvm_base_console_frame_release(&frame);
    kvm_base_console_frame_release(&previous);
    kvm_base_console_frame_release(&decorated);
    kvm_base_console_frame_release(&same);
}

int main(void)
{
    lib_test_assert(kvm_base_frame_exchange_create(sizeof(kvm_types_text_frame),
        kvm_base_console_frame_retire, &kvm_console_test_frames) == LIB_STATUS_OK);
    kvm_console_test_check_retirement(0);
    kvm_console_test_check_retirement(1);
    kvm_console_test_check_io_failure(1, LIB_STATUS_OK);
    kvm_console_test_check_io_failure(0, LIB_STATUS_IO_ERROR);
    kvm_console_test_check_io_failure(0, LIB_STATUS_OK);
    kvm_console_test_check_activation_frame();
    kvm_console_test_check_ack();
    kvm_console_test_check_input_reset();
    kvm_console_test_check_invalid_control();
    kvm_console_test_check_character_banks();
    kvm_base_frame_exchange_destroy(kvm_console_test_frames);
    return 0;
}
