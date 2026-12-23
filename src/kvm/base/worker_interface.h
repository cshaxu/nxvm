#ifndef KVM_BASE_WORKER_INTERFACE_H
#define KVM_BASE_WORKER_INTERFACE_H

#include "kvm/base/component_interface.h"
#include "kvm/base/mailbox_interface.h"

#include "lib/types/atomic_interface.h"

/* Every return guarantees worker/callback quiescence, including cleanup errors. */
typedef lib_status (*kvm_component_join_fn)(kvm_component *component);
typedef void (*kvm_component_dispose_fn)(kvm_component *component);

struct kvm_component {
    kvm_component_mailboxes mailboxes;
    kvm_input_sink input_sink;
    void *input_context;
    kvm_component_failure_sink failure_sink;
    void *failure_context;
    kvm_hotkey_matcher hotkey_matcher;
    lib_u64 source_identity;
    lib_atomic_i32 stopping;
    lib_atomic_i32 failure;
    kvm_component_join_fn join_worker;
    kvm_component_dispose_fn dispose;
};

/* Internal construction only. Each leaf validates both required sinks before
 * allocating its component and supplies its own join and dispose functions. */
lib_status kvm_component_initialize(kvm_component *component,
    const kvm_component_options *options, kvm_component_join_fn join_worker,
    kvm_component_dispose_fn dispose);
/* Notify the borrowed exchange after the producer's typed commit.
 * Closure or terminal fault rejects later publications with INVALID_STATE. */
lib_status kvm_component_publish_frame(kvm_component *component,
    kvm_frame_exchange *frames);
/* Workers pass a live component, a valid event and a bound delivery sink. */
lib_bool kvm_component_emit(kvm_component *component, const kvm_input_event *event);
/* Uses the component's normal source attribution and source-local matcher,
 * but lets a leaf choose how to deliver matcher output.  This is internal:
 * leaves may filter delivery but never replace matching semantics.
 * allow_replay tags this make's eligibility for later ordinary replay. */
lib_bool kvm_component_emit_to(kvm_component *component, const kvm_input_event *event,
    kvm_input_sink delivery_sink, void *delivery_context, lib_bool allow_replay);
/* Source-local cleanup bypasses matching so withheld prefixes cannot replay
 * while a source is losing its ability to observe balanced host input. */
lib_bool kvm_component_reset_input(kvm_component *component);
lib_status kvm_component_enqueue_control(kvm_component *component,
    const kvm_component_control *control);
lib_bool kvm_component_take_control(kvm_component *component, kvm_component_control *control);
void kvm_component_acknowledge(kvm_component *component, lib_status status);
void kvm_component_retire(kvm_component *component, lib_status status);
/* Terminal failure: closes admission and reports once on the detecting thread,
 * then wakes the worker. Retirement follows input quiescence, not reporting. */
void kvm_component_fail(kvm_component *component, lib_status status);

#endif
