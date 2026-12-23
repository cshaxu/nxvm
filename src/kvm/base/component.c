#include "kvm/base/worker_interface.h"
#include "lib/types/atomic_interface.h"

static lib_atomic_u64 kvm_component_next_source_identity = 1u;

/* Component-local allocator: identities never wrap into a second epoch. */
static lib_status kvm_component_allocate_source_identity(lib_atomic_u64 *next,
    lib_u64 *out_identity)
{
    lib_u64 identity = lib_atomic_u64_load_explicit(next, LIB_MEMORY_ORDER_RELAXED);
    for (;;) {
        /* Zero is written only after UINT64_MAX has been issued.  Do not use
         * fetch-add here: its next failed call would wrap zero to one and
         * eventually reuse a source identity. */
        if (identity == 0u) return LIB_STATUS_LIMIT_EXCEEDED;
        if (lib_atomic_u64_compare_exchange_weak_explicit(next, &identity, identity + 1u,
                LIB_MEMORY_ORDER_RELAXED, LIB_MEMORY_ORDER_RELAXED)) {
            *out_identity = identity;
            return LIB_STATUS_OK;
        }
    }
}

static void kvm_component_report_failure(kvm_component *component, lib_status status)
{
    lib_i32 expected = LIB_STATUS_OK;
    if (status != LIB_STATUS_OK &&
        lib_atomic_i32_compare_exchange_strong_explicit(&component->failure,
            &expected, status, LIB_MEMORY_ORDER_ACQ_REL, LIB_MEMORY_ORDER_ACQUIRE))
        component->failure_sink(component->failure_context,
            component->source_identity, status);
}

lib_status kvm_component_initialize(kvm_component *component,
    const kvm_component_options *options, kvm_component_join_fn join_worker,
    kvm_component_dispose_fn dispose)
{
    lib_u64 identity;
    component->input_sink = options->input_sink;
    component->input_context = options->input_context;
    component->failure_sink = options->failure_sink;
    component->failure_context = options->failure_context;
    component->join_worker = join_worker;
    component->dispose = dispose;
    if (kvm_component_allocate_source_identity(&kvm_component_next_source_identity,
            &identity) != LIB_STATUS_OK)
        return LIB_STATUS_LIMIT_EXCEEDED;
    component->source_identity = identity;
    kvm_hotkey_matcher_initialize(&component->hotkey_matcher, &options->hotkeys);
    lib_atomic_i32_initialize(&component->stopping, 0);
    lib_atomic_i32_initialize(&component->failure, LIB_STATUS_OK);
    return kvm_component_mailboxes_create(&component->mailboxes);
}

lib_bool kvm_component_emit_to(kvm_component *component, const kvm_input_event *event,
    kvm_input_sink delivery_sink, void *delivery_context, lib_bool allow_replay)
{
    kvm_input_event copied;
    if (lib_atomic_i32_load_explicit(&component->stopping,
            LIB_MEMORY_ORDER_ACQUIRE) != 0) return LIB_FALSE;
    copied = *event;
    copied.source_identity = component->source_identity;
    if (!kvm_hotkey_matcher_submit(&component->hotkey_matcher, &copied,
            delivery_sink, delivery_context, allow_replay)) {
        kvm_hotkey_matcher_discard(&component->hotkey_matcher);
        kvm_component_fail(component, LIB_STATUS_IO_ERROR);
        return LIB_FALSE;
    }
    return LIB_TRUE;
}

lib_bool kvm_component_emit(kvm_component *component, const kvm_input_event *event)
{
    return kvm_component_emit_to(component, event, component->input_sink,
        component->input_context, LIB_TRUE);
}

lib_bool kvm_component_reset_input(kvm_component *component)
{
    kvm_input_event event = { .type = KVM_EVENT_INPUT_RESET };
    if (lib_atomic_i32_load_explicit(&component->stopping,
            LIB_MEMORY_ORDER_ACQUIRE) != 0) return LIB_FALSE;
    kvm_hotkey_matcher_discard(&component->hotkey_matcher);
    event.source_identity = component->source_identity;
    if (component->input_sink(component->input_context, &event)) return LIB_TRUE;
    kvm_component_fail(component, LIB_STATUS_IO_ERROR);
    return LIB_FALSE;
}

/* Accepted controls and frames belong to the worker. A failed wake
 * reports an asynchronous fault and must never invite a second submission. */
static lib_status kvm_component_notify_accepted(kvm_component *component, lib_status status)
{
    if (status != LIB_STATUS_OK) return status;
    status = kvm_component_mailboxes_notify(&component->mailboxes);
    if (status != LIB_STATUS_OK) kvm_component_fail(component, status);
    return LIB_STATUS_OK;
}

lib_status kvm_component_enqueue_control(kvm_component *component,
    const kvm_component_control *control)
{
    if (component == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return kvm_component_notify_accepted(component,
        kvm_component_mailboxes_enqueue_control(&component->mailboxes, control));
}

lib_status kvm_component_request_ack(kvm_component *component)
{
    const kvm_component_control control = { .kind = KVM_COMPONENT_CONTROL_REQUEST_ACK };
    return kvm_component_enqueue_control(component, &control);
}

lib_bool kvm_component_take_control(kvm_component *component, kvm_component_control *control)
{
    if (lib_atomic_i32_load_explicit(&component->stopping, LIB_MEMORY_ORDER_ACQUIRE))
        return LIB_FALSE;
    kvm_control_result result = kvm_component_mailboxes_take_control(&component->mailboxes, control);
    if (result == KVM_CONTROL_CLOSED)
        lib_atomic_i32_store_explicit(&component->stopping, 1, LIB_MEMORY_ORDER_RELEASE);
    return result == KVM_CONTROL_READY;
}

void kvm_component_acknowledge(kvm_component *component, lib_status status)
{
    /* Do not touch the input reader's hotkey matcher from the worker. */
    const kvm_input_event event = {
        .type = KVM_EVENT_ACK, .source_identity = component->source_identity,
        .data.ack.status = status
    };
    if (!lib_atomic_i32_load_explicit(&component->stopping, LIB_MEMORY_ORDER_ACQUIRE) &&
        !component->input_sink(component->input_context, &event))
        kvm_component_fail(component, LIB_STATUS_IO_ERROR);
}

void kvm_component_retire(kvm_component *component, lib_status status)
{
    kvm_input_event event = { .type = KVM_EVENT_SOURCE_RETIRED };
    event.source_identity = component->source_identity;
    lib_atomic_i32_store_explicit(&component->stopping, 1,
        LIB_MEMORY_ORDER_RELEASE);
    kvm_component_mailboxes_close(&component->mailboxes);
    kvm_hotkey_matcher_discard(&component->hotkey_matcher);
    kvm_component_report_failure(component, status);
    if (!component->input_sink(component->input_context, &event) && status == LIB_STATUS_OK)
        kvm_component_report_failure(component, LIB_STATUS_IO_ERROR);
}

lib_status kvm_component_publish_frame(kvm_component *component, kvm_frame_exchange *frames)
{
    if (component == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return kvm_component_notify_accepted(component,
        kvm_component_mailboxes_publish_frame(&component->mailboxes, frames));
}

lib_status kvm_component_request_stop(kvm_component *component)
{
    if (component == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (!kvm_component_mailboxes_close(&component->mailboxes)) return LIB_STATUS_OK;
    return kvm_component_notify_accepted(component, LIB_STATUS_OK);
}

lib_status kvm_component_destroy(kvm_component *component)
{
    if (component == LIB_NULL) return LIB_STATUS_OK;
    (void)kvm_component_request_stop(component);
    lib_status status = component->join_worker(component);
    kvm_hotkey_matcher_discard(&component->hotkey_matcher);
    component->dispose(component);
    return status;
}

void kvm_component_fail(kvm_component *component, lib_status status)
{
    lib_atomic_i32_store_explicit(&component->stopping, 1, LIB_MEMORY_ORDER_RELEASE);
    kvm_component_mailboxes_close(&component->mailboxes);
    /* Failure delivery must not depend on waking the worker. */
    kvm_component_report_failure(component, status);
    (void)kvm_component_mailboxes_notify(&component->mailboxes);
}
